#ifndef CC3K_WORLD_GRID_H_
#define CC3K_WORLD_GRID_H_

#include <array>
#include <cstdint>
#include <istream>
#include <memory>
#include <string>
#include <vector>
#include "actors/player.h"
#include "core/rng.h"
#include "core/types.h"
#include "world/cell.h"
#include "world/chamber.h"

namespace cc3k {

using FloorLines = std::array<std::string, kFloorHeight>;

class Grid {
    std::array<Cell, kFloorSize> cells_;
    ChamberMap chambers_;
    std::vector<Pos> enemyPositions_;
    Pos playerPos_{-1, -1};
    Pos stairPos_{-1, -1};
    int level_ = 1;
    bool merchantsHostile_ = false;
    std::string action_;
    Rng rng_;

    void applyFloorLayout(const FloorLines &lines);
    bool findFreeFloorCell(Pos &outPos, int excludedChamber = -1);
    bool findAdjacentFreeFloor(Pos origin, Pos &outPos);
    bool findAdjacentHoard(Pos origin, Pos &outPos) const;
    bool isAdjacent(Pos a, Pos b) const;

    void populateFloor(std::unique_ptr<Player> player, bool spawnBarrierSuite);
    void spawnTreasures();
    void spawnEnemies();
    void spawnPotions();
    bool spawnDragonForHoard(Pos hoardPos);
    void assignCompass();
    void linkLoadedDragons();
    void loadSymbol(char symbol, Cell &cell, char raceCode,
                    std::unique_ptr<Player> &existingPlayer);

    void handleMove(Direction dir);
    void handleAttack(Direction dir);
    void handleUsePotion(Direction dir);
    void handleTeleport(const std::string &input);
    void enemyAction();

public:
    Grid();
    explicit Grid(std::uint32_t seed);

    static bool readFloorLines(std::istream &in, FloorLines &outLines);
    static const FloorLines &loadDefaultLayout(const std::string &layoutPath = kDefaultLayoutPath);
    static bool isValidCommand(const std::string &input);

    void clearFloor();
    void initFloor(char raceCode, bool spawnBarrierSuite = false,
                   const std::string &layoutPath = kDefaultLayoutPath);
    void initFloor(std::unique_ptr<Player> existingPlayer, bool spawnBarrierSuite = false,
                   const std::string &layoutPath = kDefaultLayoutPath);
    bool loadFloorFromStream(std::istream &in, char raceCode,
                             std::unique_ptr<Player> *existingPlayer = nullptr);
    void spawnBarrierSuite();

    bool playerAction(const std::string &input);
    bool update();

    const Cell &at(int r, int c) const { return cells_[cellIndex(r, c)]; }
    Cell &at(int r, int c) { return cells_[cellIndex(r, c)]; }
    const Cell &at(Pos p) const { return cells_[cellIndex(p)]; }
    Cell &at(Pos p) { return cells_[cellIndex(p)]; }
    const std::array<Cell, kFloorSize> &cells() const { return cells_; }

    Player *player() const;
    std::unique_ptr<Player> takePlayer();
    Pos playerPos() const { return playerPos_; }
    Pos stairPos() const { return stairPos_; }

    int level() const { return level_; }
    void setLevel(int level) { level_ = level; }

    bool merchantsHostile() const { return merchantsHostile_; }
    void setMerchantsHostile(bool hostile) { merchantsHostile_ = hostile; }

    const std::string &action() const { return action_; }
    void setAction(std::string message) { action_ = std::move(message); }
    void appendAction(const std::string &message) { action_ += message; }
    void clearAction() { action_.clear(); }

    const std::vector<Pos> &enemyPositions() const { return enemyPositions_; }
    const ChamberMap &chambers() const { return chambers_; }
    Rng &rng() { return rng_; }
};

} // namespace cc3k

#endif
