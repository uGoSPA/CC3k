#include "game/game.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "io/serializer.h"
#include "world/grid.h"

namespace cc3k {

namespace {

std::string welcomeBanner(bool resuming) {
    if (resuming) {
        return "====================================\n"
               "       Welcome back to CC3k!\n"
               "====================================\n";
    }
    return "====================================\n"
           "          Welcome to CC3k!\n"
           "====================================\n";
}

std::string lossBanner() {
    return "==================================\n"
           "                                  \n"
           "             YOU LOST!            \n"
           "                                  \n"
           "   Would you like to play again?  \n"
           "         Y(yes) or N(no)          \n"
           "                                  \n"
           "==================================\n"
           "Command: ";
}

std::string winBanner(float gold) {
    std::ostringstream oss;
    oss << "============================\n"
        << "            YOU WIN.\n"
        << "       FINAL SCORE: " << static_cast<int>(gold) << "\n"
        << "============================\n\n";
    return oss.str();
}

bool isValidRaceChar(char ch) {
    const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return lower == 'h' || lower == 'd' || lower == 'e' || lower == 'o';
}

} // namespace

Game::Game(GameConfig config, std::istream &in, std::ostream &out)
    : config_(std::move(config)), in_(in),
      renderer_(out, config_.interactive, config_.useAltScreen) {}

bool Game::promptRace(char &outRace, const std::string &banner) {
    std::string notice;
    while (true) {
        std::string screen =
            banner + "Choose a race: human/dwarf/elves/orc (h/d/e/o), or q to quit\n";
        if (!notice.empty()) {
            screen += notice + "\n";
        }
        screen += "Race: ";
        renderer_.renderScreen(screen);

        std::string token;
        if (!(in_ >> token)) {
            return false;
        }
        const char ch = static_cast<char>(std::tolower(static_cast<unsigned char>(token[0])));
        if (ch == 'q') {
            return false;
        }
        if (token.size() == 1 && isValidRaceChar(ch)) {
            outRace = ch;
            return true;
        }
        notice = "Invalid race selection. Please enter h, d, e, o, or q.";
    }
}

bool Game::promptPlayAgain() {
    renderer_.renderScreen(lossBanner());
    std::string response;
    if (!(in_ >> response) || response.empty()) {
        return false;
    }
    const char ch = static_cast<char>(std::tolower(static_cast<unsigned char>(response[0])));
    return ch == 'y';
}

void Game::run() {
    std::ifstream mapFile;
    if (!config_.mapPath.empty()) {
        mapFile.open(config_.mapPath);
        if (!mapFile) {
            throw std::runtime_error("Could not open map: " + config_.mapPath);
        }
    }

    SaveData initialSave;
    bool pendingSaveLoad = config_.loadSave;
    if (pendingSaveLoad) {
        initialSave = loadSaveDataFile(config_.mapPath);
    }

    if (!config_.interactive && !config_.mapPath.empty()) {
        renderer_.writeRaw((pendingSaveLoad ? "Loading save: " : "Loading map: ") +
                           config_.mapPath + "\n");
    }

    Grid grid = config_.hasSeed ? Grid(config_.seed) : Grid();
    std::string exitSummary;

    {
        Renderer::SessionGuard session(renderer_);
        std::string banner = welcomeBanner(pendingSaveLoad);

        while (true) {
            grid.setLevel(1);
            grid.setMerchantsHostile(false);

            int barrierSuiteFloor = grid.rng().uniformInt(1, kMaxFloor);
            bool barrierSuiteSpawned = false;
            std::unique_ptr<Player> carriedPlayer;
            char chosenRace = 'h';

            if (pendingSaveLoad) {
                grid.setLevel(initialSave.level);
                chosenRace = static_cast<char>(
                    std::tolower(static_cast<unsigned char>(initialSave.race[0])));
                if (initialSave.barrierSuite) {
                    barrierSuiteSpawned = true;
                }
            } else {
                if (!promptRace(chosenRace, banner)) {
                    break;
                }
            }

            bool restartRequested = false;
            bool quitRequested = false;
            bool firstFloorOfRun = true;

            while (grid.level() <= kMaxFloor) {
                const bool shouldSpawnSuit =
                    !barrierSuiteSpawned && grid.level() == barrierSuiteFloor;

                bool loadedFromFile = false;
                if (mapFile.is_open()) {
                    loadedFromFile = grid.loadFloorFromStream(
                        mapFile, chosenRace, carriedPlayer ? &carriedPlayer : nullptr);
                }

                if (!loadedFromFile) {
                    if (firstFloorOfRun && !carriedPlayer) {
                        grid.initFloor(chosenRace, shouldSpawnSuit, config_.defaultLayoutPath);
                    } else {
                        grid.initFloor(std::move(carriedPlayer), shouldSpawnSuit,
                                       config_.defaultLayoutPath);
                    }
                    if (shouldSpawnSuit) {
                        barrierSuiteSpawned = true;
                    }
                }

                if (pendingSaveLoad) {
                    Player *pc = grid.player();
                    pc->setAtk(initialSave.atk);
                    pc->setDef(initialSave.def);
                    pc->setGold(initialSave.gold);
                    pc->setHP(initialSave.hp);
                    pc->setBarrierSuite(initialSave.barrierSuite);
                    grid.setAction("Loaded saved game.");
                    pendingSaveLoad = false;
                } else if (firstFloorOfRun) {
                    grid.setAction("Player character has spawned.");
                } else {
                    grid.setAction("PC found the stairs and arrived on floor " +
                                   std::to_string(grid.level()) + "! (All buffs cleared) ");
                }
                firstFloorOfRun = false;

                bool needRender = true;
                std::string notice;

                while (grid.player() != nullptr && !grid.player()->isDead()) {
                    if (needRender || config_.interactive) {
                        renderer_.renderFrame(grid, notice, true);
                        grid.clearAction();
                        notice.clear();
                        needRender = false;
                    } else {
                        if (!notice.empty()) {
                            renderer_.writeRaw(notice + "\n");
                            notice.clear();
                        }
                        renderer_.writeRaw("Command: ");
                    }

                    std::string input;
                    if (!(in_ >> input)) {
                        quitRequested = true;
                        break;
                    }

                    if (input == "r") {
                        banner = "================================\n"
                                 "         PC reset the game\n"
                                 "================================\n";
                        if (!config_.interactive) {
                            renderer_.writeRaw(banner);
                        }
                        if (mapFile.is_open()) {
                            mapFile.clear();
                            mapFile.seekg(0);
                        }
                        restartRequested = true;
                        break;
                    }
                    if (input == "q") {
                        quitRequested = true;
                        break;
                    }
                    if (input == "s") {
                        if (config_.interactive) {
                            renderer_.renderFrame(grid, "Enter filename to save:", false);
                            renderer_.writeRaw("Save path: ");
                        } else {
                            renderer_.writeRaw("Where you wish to save: ");
                        }
                        std::string filename;
                        if (!(in_ >> filename)) {
                            quitRequested = true;
                            break;
                        }
                        saveGameFiles(grid, filename);
                        exitSummary = "Saved!\n";
                        quitRequested = true;
                        break;
                    }

                    if (grid.playerAction(input)) {
                        needRender = true;
                        const bool reachedStair = grid.update();
                        if (reachedStair) {
                            grid.player()->clearBuffs();
                            grid.player()->setCompass(false);
                            carriedPlayer = grid.takePlayer();
                            break;
                        }
                    } else {
                        notice = "Invalid Input.";
                    }
                }

                if (quitRequested) {
                    break;
                }
                if (restartRequested) {
                    break;
                }
                if (grid.player() != nullptr && grid.player()->isDead()) {
                    // Render the final state showing the fatal hit in standard mode before loss
                    // screen.
                    if (!config_.interactive) {
                        renderer_.renderFrame(grid, "", false);
                    }
                    if (promptPlayAgain()) {
                        banner = welcomeBanner(false);
                        if (mapFile.is_open()) {
                            mapFile.clear();
                            mapFile.seekg(0);
                        }
                        restartRequested = true;
                        break;
                    }
                    quitRequested = true;
                    break;
                }

                grid.setLevel(grid.level() + 1);
            }

            if (quitRequested) {
                break;
            }
            if (restartRequested) {
                continue;
            }
            if (grid.level() > kMaxFloor) {
                const float finalGold = carriedPlayer ? carriedPlayer->gold() : 0.0f;
                exitSummary = winBanner(finalGold);
                break;
            }
        }
    }

    if (!exitSummary.empty()) {
        renderer_.writeRaw(exitSummary);
    }
}

} // namespace cc3k
