#include "world/chamber.h"

#include <queue>
#include <stdexcept>
#include "core/rng.h"

namespace cc3k {

ChamberMap::ChamberMap() {
    cellChamber_.fill(-1);
}

void ChamberMap::clear() {
    chambers_.clear();
    cellChamber_.fill(-1);
}

void ChamberMap::build(const std::array<Cell, kFloorSize> &cells) {
    clear();

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    std::queue<Pos> frontier;
    for (int r = 0; r < kFloorHeight; ++r) {
        for (int c = 0; c < kFloorWidth; ++c) {
            const std::size_t idx = cellIndex(r, c);
            if (!cells[idx].isChamberFloor() || cellChamber_[idx] != -1) {
                continue;
            }
            const int chamberId = static_cast<int>(chambers_.size());
            chambers_.emplace_back();
            auto &bucket = chambers_.back();

            cellChamber_[idx] = chamberId;
            frontier.push(Pos{r, c});
            while (!frontier.empty()) {
                const Pos cur = frontier.front();
                frontier.pop();
                bucket.push_back(cur);

                for (int d = 0; d < 4; ++d) {
                    const int nr = cur.r + dr[d];
                    const int nc = cur.c + dc[d];
                    if (!inBounds(nr, nc)) continue;
                    const std::size_t nidx = cellIndex(nr, nc);
                    if (cells[nidx].isChamberFloor() && cellChamber_[nidx] == -1) {
                        cellChamber_[nidx] = chamberId;
                        frontier.push(Pos{nr, nc});
                    }
                }
            }
        }
    }
}

int ChamberMap::chamberOf(Pos pos) const {
    if (!inBounds(pos)) return -1;
    return cellChamber_[cellIndex(pos)];
}

Pos ChamberMap::randomCellInChamber(std::size_t chamberIndex, Rng &rng) const {
    if (chamberIndex >= chambers_.size() || chambers_[chamberIndex].empty()) {
        throw std::out_of_range("Chamber index out of range");
    }
    const auto &bucket = chambers_[chamberIndex];
    return bucket[rng.uniformIndex(bucket.size())];
}

Pos ChamberMap::randomCell(Rng &rng, std::size_t *outChamber) const {
    if (chambers_.empty()) {
        throw std::runtime_error("No chambers available on floor");
    }
    const std::size_t chamberIdx = rng.uniformIndex(chambers_.size());
    if (outChamber != nullptr) {
        *outChamber = chamberIdx;
    }
    return randomCellInChamber(chamberIdx, rng);
}

} // namespace cc3k
