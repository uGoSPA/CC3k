#include "core/rng.h"
#include "core/types.h"
#include "test_framework.h"

using namespace cc3k;

TEST(CoreTest, PosBoundsAndIndexing) {
    Pos a{2, 5};
    Pos b{2, 5};
    Pos c{2, 6};
    Pos d{3, 0};

    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
    EXPECT_TRUE(a != c);
    EXPECT_TRUE(a < c);
    EXPECT_TRUE(c < d);
    EXPECT_FALSE(d < a);

    EXPECT_TRUE(inBounds(0, 0));
    EXPECT_TRUE(inBounds(Pos{kFloorHeight - 1, kFloorWidth - 1}));
    EXPECT_FALSE(inBounds(-1, 0));
    EXPECT_FALSE(inBounds(0, -1));
    EXPECT_FALSE(inBounds(kFloorHeight, 0));
    EXPECT_FALSE(inBounds(0, kFloorWidth));

    EXPECT_EQ(cellIndex(0, 0), static_cast<std::size_t>(0));
    EXPECT_EQ(cellIndex(Pos{1, 2}), static_cast<std::size_t>(kFloorWidth + 2));
}

TEST(CoreTest, AllDirectionsParsingDeltasAndNames) {
    struct Case {
        const char *token;
        Direction dir;
        int dr;
        int dc;
        const char *name;
    };
    const Case cases[] = {
        {"no", Direction::North, -1, 0, "North"},
        {"so", Direction::South, 1, 0, "South"},
        {"ea", Direction::East, 0, 1, "East"},
        {"we", Direction::West, 0, -1, "West"},
        {"ne", Direction::NorthEast, -1, 1, "Northeast"},
        {"nw", Direction::NorthWest, -1, -1, "Northwest"},
        {"se", Direction::SouthEast, 1, 1, "Southeast"},
        {"sw", Direction::SouthWest, 1, -1, "Southwest"},
        {"xx", Direction::None, 0, 0, ""},
    };

    for (const auto &tc : cases) {
        EXPECT_EQ(parseDirection(tc.token), tc.dir);
        const Delta d = directionDelta(tc.dir);
        EXPECT_EQ(d.dr, tc.dr);
        EXPECT_EQ(d.dc, tc.dc);
        EXPECT_EQ(std::string(directionName(tc.dir)), std::string(tc.name));
    }
}

TEST(CoreTest, RngDeterminismAndReseed) {
    Rng r1(42);
    Rng r2;
    r2.seed(42);

    for (int i = 0; i < 10; ++i) {
        const int v1 = r1.uniformInt(1, 100);
        const int v2 = r2.uniformInt(1, 100);
        EXPECT_EQ(v1, v2);
        EXPECT_TRUE(v1 >= 1 && v1 <= 100);
    }

    EXPECT_EQ(r1.uniformIndex(50), r2.uniformIndex(50));
    EXPECT_EQ(r1.coinFlip(), r2.coinFlip());
}
