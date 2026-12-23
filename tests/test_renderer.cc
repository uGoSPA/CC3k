#include <sstream>
#include "io/colour.h"
#include "io/renderer.h"
#include "test_framework.h"
#include "world/grid.h"

using namespace cc3k;

TEST(RendererTest, StandardModeHasNoInteractiveControlCodes) {
    Grid grid(7);
    grid.initFloor('h');
    grid.setAction("Player character has spawned.");

    std::ostringstream out;
    Renderer renderer(out, false);
    {
        Renderer::SessionGuard guard(renderer);
        renderer.renderFrame(grid, "", true);
    }

    const std::string output = out.str();
    EXPECT_NOT_CONTAINS(output, ansi::kEnterAltScreen);
    EXPECT_NOT_CONTAINS(output, ansi::kLeaveAltScreen);
    EXPECT_NOT_CONTAINS(output, ansi::kCursorHome);
    EXPECT_NOT_CONTAINS(output, ansi::kClearToEol);
    EXPECT_CONTAINS(output, "Race: Human Gold: 0");
    EXPECT_CONTAINS(output, "Floor: 1");
    EXPECT_CONTAINS(output, "HP: 140");
    EXPECT_CONTAINS(output, "Action: Player character has spawned.");
    EXPECT_CONTAINS(output, "Command: ");
}

TEST(RendererTest, InteractiveModeUsesAltScreenAndInPlaceOverwrite) {
    Grid grid(7);
    grid.initFloor('h');
    grid.setAction("Turn 1.");

    std::ostringstream out;
    Renderer renderer(out, true, true);
    {
        Renderer::SessionGuard guard(renderer);
        EXPECT_TRUE(renderer.inSession());

        const std::string frame1 = renderer.formatFrame(grid, "", true);
        // Per-turn frame starts at cursor home (no full-screen blanking to prevent flicker).
        EXPECT_EQ(frame1.compare(0, std::string(ansi::kCursorHome).size(), ansi::kCursorHome), 0);
        EXPECT_NOT_CONTAINS(frame1, ansi::kClearScreen);
        EXPECT_CONTAINS(frame1, ansi::kClearToEol);
        EXPECT_CONTAINS(frame1, ansi::kClearToEnd);

        renderer.renderFrame(grid, "", true);
        grid.setAction("Turn 2.");
        renderer.renderFrame(grid, "Invalid Input.", true);
    }
    EXPECT_FALSE(renderer.inSession());

    const std::string full = out.str();
    const auto enterPos = full.find(ansi::kEnterAltScreen);
    const auto leavePos = full.rfind(ansi::kLeaveAltScreen);
    EXPECT_NE(enterPos, std::string::npos);
    EXPECT_NE(leavePos, std::string::npos);
    EXPECT_TRUE(enterPos < leavePos);
    EXPECT_CONTAINS(full, "Invalid Input.");

    // Count cursor-home redraws: 1 at beginSession + 2 rendered frames = 3.
    std::size_t homeCount = 0;
    std::size_t pos = 0;
    const std::string home(ansi::kCursorHome);
    while ((pos = full.find(home, pos)) != std::string::npos) {
        ++homeCount;
        pos += home.size();
    }
    EXPECT_EQ(homeCount, static_cast<std::size_t>(3));
}

TEST(RendererTest, RevealedStairIsRenderedAsBackslash) {
    Grid grid(5);
    grid.initFloor('h');

    const Pos stair = grid.stairPos();
    EXPECT_FALSE(grid.at(stair).isStairRevealed());
    std::ostringstream out;
    Renderer renderer(out, false);
    const std::string hiddenFrame = renderer.formatFrame(grid);
    EXPECT_NOT_CONTAINS(hiddenFrame, ansi::kCyanBright);

    grid.at(stair).revealStair();
    const std::string revealedFrame = renderer.formatFrame(grid);
    EXPECT_CONTAINS(revealedFrame, std::string(ansi::kCyanBright) + "\\" + ansi::kReset);
}

TEST(RendererTest, InteractiveNoAltScreenAndScreenTrailingNewline) {
    Grid grid(8);
    grid.initFloor('h', true);

    std::ostringstream out;
    Renderer renderer(out, true, false);
    EXPECT_TRUE(renderer.isInteractive());
    {
        Renderer::SessionGuard guard(renderer);
        renderer.renderScreen("Banner", true);
        renderer.renderFrame(grid, "", false);
    }

    const std::string text = out.str();
    EXPECT_NOT_CONTAINS(text, ansi::kEnterAltScreen);
    EXPECT_NOT_CONTAINS(text, ansi::kLeaveAltScreen);
    EXPECT_CONTAINS(text, ansi::kCursorHome);
    EXPECT_CONTAINS(text, ansi::kBlueBg); // Barrier Suite rendered in color
    EXPECT_CONTAINS(text, std::string("Banner") + ansi::kClearToEol + "\n" + ansi::kClearToEnd);

    std::ostringstream stdOut;
    Renderer stdRenderer(stdOut, false);
    EXPECT_FALSE(stdRenderer.isInteractive());
    stdRenderer.renderScreen("Hello", true);
    EXPECT_EQ(stdOut.str(), std::string("Hello\n"));
}
