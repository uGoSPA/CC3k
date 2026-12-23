#include <cstdlib>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "test_framework.h"
#include "world/grid.h"

using namespace cc3k;

namespace {

std::string makeBlankRoomMap(const std::vector<std::pair<Pos, char>> &entities) {
    FloorLines lines = Grid::loadDefaultLayout();
    for (const auto &entry : entities) {
        lines[static_cast<std::size_t>(entry.first.r)][static_cast<std::size_t>(entry.first.c)] =
            entry.second;
    }
    std::ostringstream oss;
    for (const auto &line : lines) {
        oss << line << '\n';
    }
    return oss.str();
}

} // namespace

TEST(WorldTest, ChamberDetectionFindsFiveChambers) {
    Grid grid(42);
    grid.initFloor('h');

    EXPECT_EQ(grid.chambers().chamberCount(), static_cast<std::size_t>(5));
    std::size_t totalFloor = 0;
    for (const auto &chamber : grid.chambers().chambers()) {
        totalFloor += chamber.size();
    }
    EXPECT_EQ(totalFloor, static_cast<std::size_t>(638));
}

TEST(WorldTest, FloorGenerationInvariantsAndDeterminism) {
    Grid g1(1337);
    g1.initFloor('h', true);

    Grid g2(1337);
    g2.initFloor('h', true);

    // Same seed produces identical placement.
    EXPECT_EQ(g1.playerPos().r, g2.playerPos().r);
    EXPECT_EQ(g1.playerPos().c, g2.playerPos().c);
    EXPECT_EQ(g1.stairPos().r, g2.stairPos().r);
    EXPECT_EQ(g1.stairPos().c, g2.stairPos().c);

    // Player and stair spawn in different chambers.
    EXPECT_NE(g1.chambers().chamberOf(g1.playerPos()), g1.chambers().chamberOf(g1.stairPos()));

    int potions = 0;
    int treasures = 0;
    int suits = 0;
    int enemies = 0;
    int compassCount = 0;

    for (const Cell &cell : g1.cells()) {
        if (cell.item() != nullptr) {
            if (cell.item()->kind() == ItemKind::Potion) ++potions;
            if (cell.item()->kind() == ItemKind::Treasure) ++treasures;
            if (cell.item()->kind() == ItemKind::BarrierSuite) ++suits;
        }
        if (cell.enemy() != nullptr) {
            ++enemies;
            if (cell.enemy()->hasCompass()) ++compassCount;
        }
    }

    EXPECT_EQ(potions, 10);
    EXPECT_EQ(treasures, 10);
    EXPECT_EQ(suits, 1);
    EXPECT_EQ(enemies, 20);
    EXPECT_EQ(compassCount, 1);
}

TEST(WorldTest, UsePotionDoesNotDestroyWallsOrTreasures) {
    // Player at (3, 3) next to top wall at (2, 3), potion at (3, 4), gold at (4, 3).
    const std::string map = makeBlankRoomMap({
        {Pos{3, 3}, '@'},
        {Pos{3, 4}, '0'},
        {Pos{4, 3}, '6'},
        {Pos{15, 5}, '\\'},
    });
    std::istringstream in(map);
    Grid grid(1);
    EXPECT_TRUE(grid.loadFloorFromStream(in, 'h'));

    // Using potion north into a wall must fail and preserve the wall.
    EXPECT_TRUE(grid.playerAction("uno"));
    EXPECT_CONTAINS(grid.action(), "Invalid Potion");
    EXPECT_EQ(grid.at(2, 3).baseTile(), '-');
    EXPECT_EQ(grid.at(2, 3).occupant(), CellOccupant::Blocked);

    // Using potion south onto gold must fail and preserve the gold.
    EXPECT_TRUE(grid.playerAction("uso"));
    EXPECT_CONTAINS(grid.action(), "Invalid Potion");
    EXPECT_TRUE(grid.at(4, 3).item() != nullptr);
    EXPECT_EQ(grid.at(4, 3).displayChar(), 'G');

    // Using potion east consumes the potion and heals the player.
    grid.player()->setHP(100);
    EXPECT_TRUE(grid.playerAction("uea"));
    EXPECT_EQ(grid.player()->hp(), 110);
    EXPECT_TRUE(grid.at(3, 4).item() == nullptr);
}

TEST(WorldTest, DragonDeathUnlocksBarrierSuiteAndCompassRevealsStair) {
    // Player at (4, 4), Barrier Suite at (4, 6), guarding Dragon at (4, 5), stair at (4, 10).
    const std::string map = makeBlankRoomMap({
        {Pos{4, 4}, '@'},
        {Pos{4, 5}, 'D'},
        {Pos{4, 6}, 'B'},
        {Pos{4, 10}, '\\'},
    });
    std::istringstream in(map);
    Grid grid(7);
    EXPECT_TRUE(grid.loadFloorFromStream(in, 'h'));

    // Dragon is the only enemy, so it holds the compass and guards 'B'.
    EXPECT_TRUE(grid.at(4, 6).item() != nullptr);
    EXPECT_TRUE(grid.at(4, 6).item()->isLocked());
    EXPECT_FALSE(grid.at(4, 10).isStairRevealed());
    EXPECT_EQ(grid.at(4, 10).displayChar(), '.');

    // Boost player Atk to one-shot the Dragon.
    grid.player()->setAtk(500);
    EXPECT_TRUE(grid.playerAction("aea"));

    // Dragon dead -> compass reveals stair, Barrier Suite unlocked.
    EXPECT_TRUE(grid.at(4, 5).enemy() == nullptr);
    EXPECT_TRUE(grid.at(4, 10).isStairRevealed());
    EXPECT_EQ(grid.at(4, 10).displayChar(), '\\');
    EXPECT_FALSE(grid.at(4, 6).item()->isLocked());

    // Move east twice to pick up the unlocked Barrier Suite.
    EXPECT_TRUE(grid.playerAction("ea"));
    EXPECT_TRUE(grid.playerAction("ea"));
    EXPECT_TRUE(grid.player()->hasBarrierSuite());
    EXPECT_EQ(grid.playerPos().r, 4);
    EXPECT_EQ(grid.playerPos().c, 6);
}

TEST(WorldTest, MerchantHostilityAndHoardDrop) {
    const std::string map = makeBlankRoomMap({
        {Pos{4, 4}, '@'},
        {Pos{4, 5}, 'M'},
        {Pos{4, 10}, 'M'},
        {Pos{15, 5}, '\\'},
    });
    std::istringstream in(map);
    Grid grid(2);
    EXPECT_TRUE(grid.loadFloorFromStream(in, 'h'));

    EXPECT_FALSE(grid.merchantsHostile());
    EXPECT_FALSE(grid.at(4, 5).enemy()->isActive());
    EXPECT_FALSE(grid.at(4, 10).enemy()->isActive());

    // First attack angers all merchants.
    EXPECT_TRUE(grid.playerAction("aea"));
    EXPECT_TRUE(grid.merchantsHostile());
    EXPECT_TRUE(grid.at(4, 10).enemy()->isActive());

    // Second attack kills the adjacent merchant and drops a 4-gold hoard (no double direct gold).
    EXPECT_TRUE(grid.playerAction("aea"));
    EXPECT_TRUE(grid.at(4, 5).enemy() == nullptr);
    EXPECT_TRUE(grid.at(4, 5).item() != nullptr);
    EXPECT_NEAR(grid.at(4, 5).item()->value(), 4.0f, 1e-5);
    EXPECT_NEAR(grid.player()->gold(), 0.0f, 1e-5);

    // Stepping onto the merchant hoard grants 4 gold.
    EXPECT_TRUE(grid.playerAction("ea"));
    EXPECT_NEAR(grid.player()->gold(), 4.0f, 1e-5);
}

TEST(WorldTest, TeleportValidationAndStairCompletion) {
    const std::string map = makeBlankRoomMap({
        {Pos{4, 4}, '@'},
        {Pos{4, 10}, '\\'},
    });
    std::istringstream in(map);
    Grid grid(3);
    EXPECT_TRUE(grid.loadFloorFromStream(in, 'h'));

    // Malformed / out-of-bounds teleports are rejected.
    EXPECT_FALSE(Grid::isValidCommand("t"));
    EXPECT_FALSE(Grid::isValidCommand("t9999"));
    EXPECT_FALSE(Grid::isValidCommand("tabcd"));
    EXPECT_FALSE(grid.playerAction("t9999"));

    // Teleporting into a wall does not move the player.
    EXPECT_TRUE(grid.playerAction("t0000"));
    EXPECT_EQ(grid.playerPos().r, 4);
    EXPECT_EQ(grid.playerPos().c, 4);

    // Teleporting onto the stair tile moves player there and update() reports floor complete.
    EXPECT_TRUE(grid.playerAction("t0410"));
    EXPECT_EQ(grid.playerPos().r, 4);
    EXPECT_EQ(grid.playerPos().c, 10);
    EXPECT_TRUE(grid.update());
}

TEST(WorldTest, DragonHoardProximityActivationAndGuarding) {
    // Hoard at (4, 6), Dragon at (4, 5), Player starts far away at (4, 15).
    const std::string map = makeBlankRoomMap({
        {Pos{4, 15}, '@'},
        {Pos{4, 5}, 'D'},
        {Pos{4, 6}, '9'},
        {Pos{15, 5}, '\\'},
    });
    std::istringstream in(map);
    Grid grid(12);
    EXPECT_TRUE(grid.loadFloorFromStream(in, 'h'));

    // Far from hoard -> Dragon stays inactive and stays adjacent to (4, 6).
    EXPECT_FALSE(grid.at(4, 5).enemy()->isActive());
    grid.update();
    Pos dragonPos = grid.enemyPositions().front();
    EXPECT_TRUE(std::abs(dragonPos.r - 4) <= 1 && std::abs(dragonPos.c - 6) <= 1);
    EXPECT_FALSE(grid.at(dragonPos).enemy()->isActive());

    // Teleport player to a free tile adjacent to the hoard (4, 6) -> Dragon activates on update().
    const std::string targetCmd = (dragonPos == Pos{4, 7}) ? "t0306" : "t0407";
    EXPECT_TRUE(grid.playerAction(targetCmd));
    EXPECT_NE(grid.playerPos().c, 15);
    grid.update();
    dragonPos = grid.enemyPositions().front();
    EXPECT_TRUE(grid.at(dragonPos).enemy()->isActive());
}

TEST(WorldTest, MovementNoticesCollisionsAndEnemyCombat) {
    // Player at (4, 4); wall at (2, 4); potion at (4, 6); locked hoard + dragon at (4, 10)/(4, 11);
    // unlocked Barrier Suite at (5, 6); Werewolf at (3, 4).
    const std::string map = makeBlankRoomMap({
        {Pos{4, 4}, '@'},
        {Pos{3, 4}, 'W'},
        {Pos{4, 6}, '0'},
        {Pos{6, 7}, 'B'},
        {Pos{4, 10}, '9'},
        {Pos{4, 11}, 'D'},
        {Pos{15, 5}, '\\'},
    });
    std::istringstream in(map);
    Grid grid(99);
    EXPECT_TRUE(grid.loadFloorFromStream(in, 'h'));

    // Barrier Suite with no adjacent dragon is automatically unlocked on load.
    EXPECT_FALSE(grid.at(6, 7).item()->isLocked());

    // Moving east puts player adjacent to potion (4, 6) -> action reports seeing unknown potion.
    EXPECT_TRUE(grid.playerAction("ea"));
    EXPECT_CONTAINS(grid.action(), "sees an unknown potion");

    // Trying to walk onto the potion is blocked cleanly.
    EXPECT_TRUE(grid.playerAction("ea"));
    EXPECT_CONTAINS(grid.action(), "There is a potion in this direction");
    EXPECT_EQ(grid.playerPos().c, 5);

    // Moving east from (6, 5) to (6, 6) puts player adjacent only to Barrier Suite at (6, 7).
    EXPECT_TRUE(grid.playerAction("t0605"));
    EXPECT_TRUE(grid.playerAction("ea"));
    EXPECT_CONTAINS(grid.action(), "sees Barrier Suit");

    // Walking into a wall is rejected with Invalid Direction.
    EXPECT_TRUE(grid.playerAction("t0304"));
    // (3, 4) has Werewolf, so teleport onto occupied tile fails.
    EXPECT_CONTAINS(grid.action(), "Invalid Teleport");

    EXPECT_TRUE(grid.playerAction("t0303"));
    EXPECT_TRUE(grid.playerAction("no"));
    EXPECT_CONTAINS(grid.action(), "Invalid Direction");

    // Attacking empty space reports Invalid object.
    EXPECT_TRUE(grid.playerAction("awe"));
    EXPECT_CONTAINS(grid.action(), "Invalid object");

    // Stepping into a locked dragon hoard fails while dragon is alive.
    EXPECT_TRUE(grid.playerAction("t0409"));
    EXPECT_TRUE(grid.playerAction("ea"));
    EXPECT_CONTAINS(grid.action(), "The dragon is still alive");
    EXPECT_EQ(grid.playerPos().c, 9);

    // Run several updates next to the Werewolf to exercise both enemy hit and miss branches.
    EXPECT_TRUE(grid.playerAction("t0303"));
    bool sawHit = false;
    bool sawMiss = false;
    for (int i = 0; i < 12 && (!sawHit || !sawMiss); ++i) {
        grid.clearAction();
        grid.update();
        if (grid.action().find("damage to PC") != std::string::npos) sawHit = true;
        if (grid.action().find("attack misses") != std::string::npos) sawMiss = true;
    }
    EXPECT_TRUE(sawHit || sawMiss);
}

TEST(WorldTest, ErrorPathsCrlfFallbackStairAndCellHelpers) {
    // Cell direct constructor.
    Cell c(Pos{1, 2}, '.');
    EXPECT_EQ(c.pos().r, 1);
    EXPECT_EQ(c.pos().c, 2);
    EXPECT_TRUE(c.isFreeFloor());

    // ChamberMap out-of-range and empty errors.
    ChamberMap emptyChambers;
    Rng rng(1);
    EXPECT_TRUE(emptyChambers.empty());
    EXPECT_EQ(emptyChambers.chamberOf(Pos{-1, 0}), -1);
    EXPECT_THROWS(emptyChambers.randomCell(rng), std::runtime_error);
    EXPECT_THROWS(emptyChambers.randomCellInChamber(0, rng), std::out_of_range);

    // Invalid race, null player, missing layout file.
    Grid g(5);
    EXPECT_THROWS(g.initFloor('z'), std::invalid_argument);
    EXPECT_THROWS(g.initFloor(std::unique_ptr<Player>(nullptr)), std::invalid_argument);
    EXPECT_THROWS(g.initFloor('h', false, "/tmp/cc3k_nonexistent_layout.txt"), std::runtime_error);

    // CRLF map without explicit stair automatically places a fallback stair and reveals it when no
    // enemies exist.
    FloorLines base = Grid::loadDefaultLayout();
    base[4][4] = '@';
    std::ostringstream crlfMap;
    for (const auto &line : base) {
        crlfMap << line << "\r\n";
    }
    std::istringstream inCrlf(crlfMap.str());
    EXPECT_TRUE(g.loadFloorFromStream(inCrlf, 'h'));
    EXPECT_TRUE(inBounds(g.stairPos()));
    EXPECT_TRUE(g.at(g.stairPos()).isStairRevealed());

    // Map missing '@' throws.
    FloorLines noPlayer = Grid::loadDefaultLayout();
    std::ostringstream missingPlayerOut;
    for (const auto &line : noPlayer) {
        missingPlayerOut << line << '\n';
    }
    std::istringstream missingPlayerIn(missingPlayerOut.str());
    EXPECT_THROWS(g.loadFloorFromStream(missingPlayerIn, 'h'), std::runtime_error);

    // Truncated map (< 25 lines) throws.
    std::istringstream truncated(base[0] + "\n" + base[1] + "\n");
    EXPECT_THROWS(g.loadFloorFromStream(truncated, 'h'), std::runtime_error);

    // Merchant hostility flag persists into newly loaded floors.
    g.setMerchantsHostile(true);
    const std::string merchMap = makeBlankRoomMap({
        {Pos{4, 4}, '@'},
        {Pos{4, 10}, 'M'},
        {Pos{15, 5}, '\\'},
    });
    std::istringstream merchIn(merchMap);
    EXPECT_TRUE(g.loadFloorFromStream(merchIn, 'h'));
    EXPECT_TRUE(g.at(4, 10).enemy()->isActive());
}
