#ifndef CC3K_WORLD_CHAMBER_H_
#define CC3K_WORLD_CHAMBER_H_

#include <array>
#include <cstddef>
#include <vector>
#include "core/types.h"
#include "world/cell.h"

namespace cc3k {

class Rng;

class ChamberMap {
    std::vector<std::vector<Pos>> chambers_;
    std::array<int, kFloorSize> cellChamber_;

public:
    ChamberMap();

    void clear();
    void build(const std::array<Cell, kFloorSize> &cells);

    bool empty() const { return chambers_.empty(); }
    std::size_t chamberCount() const { return chambers_.size(); }
    int chamberOf(Pos pos) const;

    const std::vector<std::vector<Pos>> &chambers() const { return chambers_; }

    Pos randomCellInChamber(std::size_t chamberIndex, Rng &rng) const;
    Pos randomCell(Rng &rng, std::size_t *outChamber = nullptr) const;
};

} // namespace cc3k

#endif
