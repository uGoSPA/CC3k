#ifndef CC3K_CORE_TYPES_H_
#define CC3K_CORE_TYPES_H_

#include <cstddef>
#include <string>

namespace cc3k {

constexpr int kFloorHeight = 25;
constexpr int kFloorWidth = 79;
constexpr std::size_t kFloorSize =
    static_cast<std::size_t>(kFloorHeight) * static_cast<std::size_t>(kFloorWidth);
constexpr int kMaxFloor = 5;
constexpr char kDefaultLayoutPath[] = "assets/layout.txt";

struct Pos {
    int r = 0;
    int c = 0;

    constexpr Pos() = default;
    constexpr Pos(int row, int col) : r(row), c(col) {}

    constexpr bool operator==(const Pos &other) const { return r == other.r && c == other.c; }
    constexpr bool operator!=(const Pos &other) const { return !(*this == other); }
    constexpr bool operator<(const Pos &other) const {
        return r < other.r || (r == other.r && c < other.c);
    }
};

constexpr bool inBounds(int r, int c) {
    return r >= 0 && r < kFloorHeight && c >= 0 && c < kFloorWidth;
}

constexpr bool inBounds(Pos p) {
    return inBounds(p.r, p.c);
}

constexpr std::size_t cellIndex(int r, int c) {
    return static_cast<std::size_t>(r) * static_cast<std::size_t>(kFloorWidth) +
           static_cast<std::size_t>(c);
}

constexpr std::size_t cellIndex(Pos p) {
    return cellIndex(p.r, p.c);
}

struct Delta {
    int dr = 0;
    int dc = 0;
};

enum class Direction { None, North, South, East, West, NorthEast, NorthWest, SouthEast, SouthWest };

inline Direction parseDirection(const std::string &token) {
    if (token == "no") return Direction::North;
    if (token == "so") return Direction::South;
    if (token == "ea") return Direction::East;
    if (token == "we") return Direction::West;
    if (token == "ne") return Direction::NorthEast;
    if (token == "nw") return Direction::NorthWest;
    if (token == "se") return Direction::SouthEast;
    if (token == "sw") return Direction::SouthWest;
    return Direction::None;
}

inline Delta directionDelta(Direction dir) {
    switch (dir) {
    case Direction::North: return {-1, 0};
    case Direction::South: return {1, 0};
    case Direction::East: return {0, 1};
    case Direction::West: return {0, -1};
    case Direction::NorthEast: return {-1, 1};
    case Direction::NorthWest: return {-1, -1};
    case Direction::SouthEast: return {1, 1};
    case Direction::SouthWest: return {1, -1};
    case Direction::None: return {0, 0};
    }
    return {0, 0};
}

inline const char *directionName(Direction dir) {
    switch (dir) {
    case Direction::North: return "North";
    case Direction::South: return "South";
    case Direction::East: return "East";
    case Direction::West: return "West";
    case Direction::NorthEast: return "Northeast";
    case Direction::NorthWest: return "Northwest";
    case Direction::SouthEast: return "Southeast";
    case Direction::SouthWest: return "Southwest";
    case Direction::None: return "";
    }
    return "";
}

} // namespace cc3k

#endif
