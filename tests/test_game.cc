#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "game/game.h"
#include "io/colour.h"
#include "io/serializer.h"
#include "test_framework.h"
#include "world/grid.h"

using namespace cc3k;

namespace {

std::size_t countOccurrences(const std::string &text, const std::string &needle) {
    std::size_t count = 0;
    std::size_t pos = 0;
    while ((pos = text.find(needle, pos)) != std::string::npos) {
        ++count;
        pos += needle.size();
    }
    return count;
}

} // namespace

TEST(GameTest, StandardModeBasicSessionAndEofHandling) {
    // Select invalid race 'z', then Human 'h', move east, bad command, restart, Elves 'e', quit.
    std::istringstream in("z\nh\nea\nbadcmd\nr\ne\nq\n");
    std::ostringstream out;

    GameConfig cfg;
    cfg.interactive = false;
    cfg.hasSeed = true;
    cfg.seed = 42;

    Game game(cfg, in, out);
    game.run();

    const std::string output = out.str();
    EXPECT_CONTAINS(output, "Invalid race selection");
    EXPECT_CONTAINS(output, "Race: Human");
    EXPECT_CONTAINS(output, "Invalid Input.");
    EXPECT_CONTAINS(output, "PC reset the game");
    EXPECT_CONTAINS(output, "Race: Elves");
    EXPECT_NOT_CONTAINS(output, ansi::kEnterAltScreen);

    // Abrupt EOF terminates cleanly without hanging.
    std::istringstream eofIn("h\nno");
    std::ostringstream eofOut;
    Game eofGame(cfg, eofIn, eofOut);
    eofGame.run();
    EXPECT_CONTAINS(eofOut.str(), "Race: Human");
}

TEST(GameTest, InteractiveModeOverwritesInPlaceEachRound) {
    // Human, 3 turns (ea, we, badcmd), then quit.
    std::istringstream in("h\nea\nwe\nbadcmd\nq\n");
    std::ostringstream out;

    GameConfig cfg;
    cfg.interactive = true;
    cfg.hasSeed = true;
    cfg.seed = 42;

    Game game(cfg, in, out);
    game.run();

    const std::string output = out.str();
    EXPECT_CONTAINS(output, ansi::kEnterAltScreen);
    EXPECT_CONTAINS(output, ansi::kLeaveAltScreen);
    EXPECT_CONTAINS(output, "Invalid Input.");
    // Multiple cursor-home overwrites occur across race screen + 4 frames.
    EXPECT_TRUE(countOccurrences(output, ansi::kCursorHome) >= 5);
    // Only the single initial clear-screen at session start (no per-turn blanking).
    EXPECT_EQ(countOccurrences(output, ansi::kClearScreen), static_cast<std::size_t>(1));
}

TEST(GameTest, FiveFloorVictoryInInteractiveModePrintsSummaryAfterExit) {
    // Create a clean 5-floor test map with player at (4,4), gold at (4,5), stair at (4,6).
    const FloorLines base = Grid::loadDefaultLayout();
    const std::string tmpMap = "/tmp/cc3k_test_5floor_win.txt";
    {
        std::ofstream f(tmpMap);
        for (int floor = 0; floor < 5; ++floor) {
            FloorLines lines = base;
            lines[4][4] = '@';
            lines[4][5] = '7'; // Small hoard (2 gold)
            lines[4][6] = '\\';
            for (const auto &line : lines) {
                f << line << '\n';
            }
        }
    }

    // Dwarf (2x gold): 5 floors * 2 gold * 2x = 20 final score!
    std::istringstream in("d\nea\nea\nea\nea\nea\nea\nea\nea\nea\nea\n");
    std::ostringstream out;

    GameConfig cfg;
    cfg.interactive = true;
    cfg.hasSeed = true;
    cfg.seed = 1;
    cfg.mapPath = tmpMap;

    Game game(cfg, in, out);
    game.run();
    std::remove(tmpMap.c_str());

    const std::string output = out.str();
    const auto leavePos = output.rfind(ansi::kLeaveAltScreen);
    const auto winPos = output.find("YOU WIN.");
    EXPECT_NE(leavePos, std::string::npos);
    EXPECT_NE(winPos, std::string::npos);
    // Victory summary is emitted AFTER leaving the alternate screen so it stays visible.
    EXPECT_TRUE(winPos > leavePos);
    EXPECT_CONTAINS(output, "FINAL SCORE: 20");
}

TEST(GameTest, SaveAndReloadEndToEnd) {
    const std::string tmpSave = "/tmp/cc3k_test_save_roundtrip.txt";
    const std::string tmpData = saveDataPath(tmpSave);
    std::remove(tmpSave.c_str());
    std::remove(tmpData.c_str());

    // Start a Dwarf game, save to tmpSave.
    {
        std::istringstream in("d\ns\n" + tmpSave + "\n");
        std::ostringstream out;
        GameConfig cfg;
        cfg.hasSeed = true;
        cfg.seed = 9;
        Game game(cfg, in, out);
        game.run();
        EXPECT_CONTAINS(out.str(), "Saved!");
    }

    // Reload from tmpSave in read mode and quit immediately.
    {
        std::istringstream in("q\n");
        std::ostringstream out;
        GameConfig cfg;
        cfg.mapPath = tmpSave;
        cfg.loadSave = true;
        cfg.hasSeed = true;
        cfg.seed = 9;
        Game game(cfg, in, out);
        game.run();
        EXPECT_CONTAINS(out.str(), "Race: Dwarf");
        EXPECT_CONTAINS(out.str(), "Loaded saved game.");
    }

    std::remove(tmpSave.c_str());
    std::remove(tmpData.c_str());
}

TEST(GameTest, MultiFloorMapFallsBackToProceduralFloors) {
    // examples/maps/layout1.txt has 2 floors:
    // Floor 1 stair is at (15, 9); Floor 2 stair is at (15, 9).
    // Teleport to stair twice to enter procedural floor 3, then quit.
    std::istringstream in("h\nt1509\nt1509\nq\n");
    std::ostringstream out;

    GameConfig cfg;
    cfg.mapPath = "examples/maps/layout1.txt";
    cfg.hasSeed = true;
    cfg.seed = 7;

    Game game(cfg, in, out);
    game.run();

    const std::string output = out.str();
    EXPECT_CONTAINS(output, "Floor: 1");
    EXPECT_CONTAINS(output, "Floor: 2");
    EXPECT_CONTAINS(output, "Floor: 3");
}

TEST(GameTest, DeathPromptSupportsDeclineAndRestart) {
    // Dwarf starts at 100 HP; 10 PH potions (-10 HP each) deterministically kill the player.
    const FloorLines base = Grid::loadDefaultLayout();
    const std::string tmpMap = "/tmp/cc3k_test_death.txt";
    {
        std::ofstream f(tmpMap);
        FloorLines lines = base;
        lines[4][4] = '@';
        lines[3][4] = '3'; // PH (-10 HP)
        lines[5][4] = '3';
        lines[4][3] = '3';
        lines[4][5] = '3';
        lines[3][3] = '3';
        lines[3][5] = '3';
        lines[5][3] = '3';
        lines[5][5] = '3';
        lines[4][6] = '3';
        lines[4][7] = '3';
        lines[15][5] = '\\';
        for (const auto &line : lines) {
            f << line << '\n';
        }
    }

    // Drink 8 adjacent PH, step east, drink east (9th), step east, drink east (10th -> 0 HP!).
    // Then answer 'y' to restart, choose 'h', and quit.
    std::istringstream in("d\nuno\nuso\nuwe\nuea\nunw\nune\nusw\nuse\nea\nuea\nea\nuea\ny\nh\nq\n");
    std::ostringstream out;

    GameConfig cfg;
    cfg.mapPath = tmpMap;
    cfg.hasSeed = true;
    cfg.seed = 1;

    Game game(cfg, in, out);
    game.run();
    std::remove(tmpMap.c_str());

    const std::string output = out.str();
    EXPECT_CONTAINS(output, "YOU LOST!");
    EXPECT_CONTAINS(output, "Race: Human");
}

TEST(GameTest, QuitAtRacePromptSaveInInteractiveAndMissingMap) {
    // Missing map path throws.
    {
        std::istringstream in("h\nq\n");
        std::ostringstream out;
        GameConfig cfg;
        cfg.mapPath = "/tmp/cc3k_missing_map_file.txt";
        Game game(cfg, in, out);
        EXPECT_THROWS(game.run(), std::runtime_error);
    }

    // Quit and EOF at race prompt exit cleanly.
    {
        std::istringstream in("q\n");
        std::ostringstream out;
        GameConfig cfg;
        cfg.hasSeed = true;
        cfg.seed = 3;
        Game game(cfg, in, out);
        game.run();
        EXPECT_NOT_CONTAINS(out.str(), "Command:");
    }
    {
        std::istringstream in("");
        std::ostringstream out;
        GameConfig cfg;
        cfg.hasSeed = true;
        cfg.seed = 3;
        Game game(cfg, in, out);
        game.run();
    }

    // Save in interactive mode + reload save with barrierSuite=1 + decline play again / EOF.
    const std::string tmpSave = "/tmp/cc3k_test_interactive_save.txt";
    const std::string tmpData = saveDataPath(tmpSave);
    std::remove(tmpSave.c_str());
    std::remove(tmpData.c_str());
    {
        std::istringstream in("h\nr\no\ns\n" + tmpSave + "\n");
        std::ostringstream out;
        GameConfig cfg;
        cfg.interactive = true;
        cfg.hasSeed = true;
        cfg.seed = 11;
        Game game(cfg, in, out);
        game.run();
        EXPECT_CONTAINS(out.str(), "Save path:");
        EXPECT_CONTAINS(out.str(), "Saved!");
    }

    // Overwrite data file with barrierSuite=1 and reload to exercise barrierSuiteSpawned path.
    {
        std::ofstream df(tmpData);
        df << "2\nOrc\n10\n150\n30\n25\n1\n";
    }
    {
        std::istringstream in("s\n"); // EOF at save filename prompt exits cleanly
        std::ostringstream out;
        GameConfig cfg;
        cfg.mapPath = tmpSave;
        cfg.loadSave = true;
        cfg.hasSeed = true;
        cfg.seed = 11;
        Game game(cfg, in, out);
        game.run();
        EXPECT_CONTAINS(out.str(), "Floor: 2");
        EXPECT_CONTAINS(out.str(), "Race: Orc");
    }

    std::remove(tmpSave.c_str());
    std::remove(tmpData.c_str());
}
