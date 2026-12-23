#include "world/grid.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <unordered_map>
#include "actors/enemy.h"
#include "items/barriersuite.h"
#include "items/potion.h"
#include "items/treasure.h"

namespace cc3k {

namespace {

constexpr int kTargetTreasures = 10;
constexpr int kTargetPotions = 10;
constexpr int kTargetEnemies = 20;

bool isTerrainChar(char ch) {
    return ch == '.' || ch == '#' || ch == '+' || ch == '-' || ch == '|' || ch == ' ';
}

bool parseTeleportCoords(const std::string &input, Pos &outPos) {
    if (input.size() != 5 || input[0] != 't') {
        return false;
    }
    for (std::size_t i = 1; i < 5; ++i) {
        if (!std::isdigit(static_cast<unsigned char>(input[i]))) {
            return false;
        }
    }
    const int r = (input[1] - '0') * 10 + (input[2] - '0');
    const int c = (input[3] - '0') * 10 + (input[4] - '0');
    if (!inBounds(r, c)) {
        return false;
    }
    outPos = Pos{r, c};
    return true;
}

} // namespace

Grid::Grid() = default;

Grid::Grid(std::uint32_t seed) : rng_(seed) {}

bool Grid::readFloorLines(std::istream &in, FloorLines &outLines) {
    std::string firstRow;
    if (!std::getline(in, firstRow)) {
        return false;
    }
    if (!firstRow.empty() && firstRow.back() == '\r') {
        firstRow.pop_back();
    }
    if (firstRow.size() != static_cast<std::size_t>(kFloorWidth)) {
        throw std::runtime_error("Invalid map: expected 25 rows of 79 columns per floor.");
    }
    outLines[0] = std::move(firstRow);

    for (int r = 1; r < kFloorHeight; ++r) {
        std::string row;
        if (!std::getline(in, row)) {
            throw std::runtime_error("Invalid map: expected 25 rows of 79 columns per floor.");
        }
        if (!row.empty() && row.back() == '\r') {
            row.pop_back();
        }
        if (row.size() != static_cast<std::size_t>(kFloorWidth)) {
            throw std::runtime_error("Invalid map: expected 25 rows of 79 columns per floor.");
        }
        outLines[static_cast<std::size_t>(r)] = std::move(row);
    }
    return true;
}

const FloorLines &Grid::loadDefaultLayout(const std::string &layoutPath) {
    static std::unordered_map<std::string, FloorLines> cache;
    const auto it = cache.find(layoutPath);
    if (it != cache.end()) {
        return it->second;
    }

    std::ifstream file(layoutPath);
    if (!file) {
        throw std::runtime_error("Could not open " + layoutPath +
                                 ". Run cc3k from the repository root.");
    }
    FloorLines lines;
    if (!readFloorLines(file, lines)) {
        throw std::runtime_error("Invalid map: layout file is empty: " + layoutPath);
    }
    return cache.emplace(layoutPath, std::move(lines)).first->second;
}

bool Grid::isValidCommand(const std::string &input) {
    if (input.empty()) return false;
    if (input[0] == 't') {
        Pos target;
        return parseTeleportCoords(input, target);
    }
    if (input[0] == 'a' || input[0] == 'u') {
        return parseDirection(input.substr(1)) != Direction::None;
    }
    return parseDirection(input) != Direction::None;
}

void Grid::clearFloor() {
    enemyPositions_.clear();
    chambers_.clear();
    playerPos_ = Pos{-1, -1};
    stairPos_ = Pos{-1, -1};
    action_.clear();
    for (int r = 0; r < kFloorHeight; ++r) {
        for (int c = 0; c < kFloorWidth; ++c) {
            cells_[cellIndex(r, c)].reset(Pos{r, c}, ' ');
        }
    }
}

void Grid::applyFloorLayout(const FloorLines &lines) {
    for (int r = 0; r < kFloorHeight; ++r) {
        const auto &row = lines[static_cast<std::size_t>(r)];
        for (int c = 0; c < kFloorWidth; ++c) {
            cells_[cellIndex(r, c)].reset(Pos{r, c}, row[static_cast<std::size_t>(c)]);
        }
    }
    chambers_.build(cells_);
}

bool Grid::findFreeFloorCell(Pos &outPos, int excludedChamber) {
    if (chambers_.empty()) {
        return false;
    }

    const bool canExclude = excludedChamber >= 0 && chambers_.chamberCount() > 1 &&
                            static_cast<std::size_t>(excludedChamber) < chambers_.chamberCount();

    // Fast randomized rejection sampling first.
    constexpr int kFastAttempts = 64;
    for (int attempt = 0; attempt < kFastAttempts; ++attempt) {
        std::size_t chamberIdx = 0;
        const Pos candidate = chambers_.randomCell(rng_, &chamberIdx);
        if (canExclude && static_cast<int>(chamberIdx) == excludedChamber) {
            continue;
        }
        if (at(candidate).isFreeFloor()) {
            outPos = candidate;
            return true;
        }
    }

    // Deterministic fallback across all remaining free floor cells so we never spin forever.
    std::vector<Pos> freeCells;
    for (std::size_t idx = 0; idx < chambers_.chamberCount(); ++idx) {
        if (canExclude && static_cast<int>(idx) == excludedChamber) {
            continue;
        }
        for (const Pos &p : chambers_.chambers()[idx]) {
            if (at(p).isFreeFloor()) {
                freeCells.push_back(p);
            }
        }
    }
    if (freeCells.empty()) {
        return false;
    }
    outPos = freeCells[rng_.uniformIndex(freeCells.size())];
    return true;
}

bool Grid::findAdjacentFreeFloor(Pos origin, Pos &outPos) {
    std::array<Pos, 8> candidates;
    std::size_t count = 0;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            const Pos p{origin.r + dr, origin.c + dc};
            if (inBounds(p) && at(p).isFreeFloor()) {
                candidates[count++] = p;
            }
        }
    }
    if (count == 0) {
        return false;
    }
    outPos = candidates[rng_.uniformIndex(count)];
    return true;
}

bool Grid::findAdjacentHoard(Pos origin, Pos &outPos) const {
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            const Pos p{origin.r + dr, origin.c + dc};
            if (!inBounds(p)) continue;
            const Item *item = at(p).item();
            if (item == nullptr) continue;
            if (item->kind() == ItemKind::BarrierSuite ||
                (item->kind() == ItemKind::Treasure && item->value() == 6.0f)) {
                outPos = p;
                return true;
            }
        }
    }
    return false;
}

bool Grid::isAdjacent(Pos a, Pos b) const {
    if (!inBounds(a) || !inBounds(b)) return false;
    const int dr = std::abs(a.r - b.r);
    const int dc = std::abs(a.c - b.c);
    return dr <= 1 && dc <= 1 && (dr != 0 || dc != 0);
}

bool Grid::spawnDragonForHoard(Pos hoardPos) {
    Pos dragonPos;
    if (!findAdjacentFreeFloor(hoardPos, dragonPos)) {
        return false;
    }
    auto dragon = std::unique_ptr<Enemy>(new Dragon());
    dragon->setHoardPos(hoardPos);
    at(dragonPos).setEnemy(std::move(dragon));
    enemyPositions_.push_back(dragonPos);
    return true;
}

void Grid::spawnTreasures() {
    for (int i = 0; i < kTargetTreasures; ++i) {
        Pos pos;
        if (!findFreeFloorCell(pos)) break;

        const int roll = rng_.uniformInt(0, 7);
        if (roll <= 4) {
            at(pos).setItem(std::unique_ptr<Item>(new Treasure(1.0f, false)));
        } else if (roll <= 6) {
            at(pos).setItem(std::unique_ptr<Item>(new Treasure(2.0f, false)));
        } else {
            at(pos).setItem(std::unique_ptr<Item>(new Treasure(6.0f, true)));
            if (!spawnDragonForHoard(pos)) {
                at(pos).item()->unlock();
            }
        }
    }
}

void Grid::spawnEnemies() {
    while (static_cast<int>(enemyPositions_.size()) < kTargetEnemies) {
        Pos pos;
        if (!findFreeFloorCell(pos)) break;

        const int roll = rng_.uniformInt(0, 17);
        std::unique_ptr<Enemy> enemy;
        if (roll <= 3) {
            enemy = std::unique_ptr<Enemy>(new Werewolf());
        } else if (roll <= 6) {
            enemy = std::unique_ptr<Enemy>(new Vampire());
        } else if (roll <= 11) {
            enemy = std::unique_ptr<Enemy>(new Goblin());
        } else if (roll <= 13) {
            enemy = std::unique_ptr<Enemy>(new Troll());
        } else if (roll <= 15) {
            enemy = std::unique_ptr<Enemy>(new Phoenix());
        } else {
            enemy = std::unique_ptr<Enemy>(new Merchant());
            if (merchantsHostile_) {
                enemy->setActive(true);
            }
        }
        at(pos).setEnemy(std::move(enemy));
        enemyPositions_.push_back(pos);
    }
}

void Grid::spawnPotions() {
    constexpr PotionType kAllPotions[6] = {PotionType::RH, PotionType::BA, PotionType::BD,
                                           PotionType::PH, PotionType::WA, PotionType::WD};
    for (int i = 0; i < kTargetPotions; ++i) {
        Pos pos;
        if (!findFreeFloorCell(pos)) break;
        at(pos).setItem(createPotion(kAllPotions[rng_.uniformIndex(6)]));
    }
}

void Grid::spawnBarrierSuite() {
    Pos pos;
    if (!findFreeFloorCell(pos)) return;
    at(pos).setItem(std::unique_ptr<Item>(new BarrierSuite(true)));
    if (!spawnDragonForHoard(pos)) {
        at(pos).item()->unlock();
    }
}

void Grid::assignCompass() {
    if (enemyPositions_.empty()) {
        if (inBounds(stairPos_)) {
            at(stairPos_).revealStair();
        }
        return;
    }
    const Pos carrier = enemyPositions_[rng_.uniformIndex(enemyPositions_.size())];
    if (Enemy *enemy = at(carrier).enemy()) {
        enemy->setCompass(true);
    }
}

void Grid::populateFloor(std::unique_ptr<Player> player, bool withBarrierSuite) {
    if (!player) {
        throw std::invalid_argument("Cannot initialize floor with null player");
    }

    Pos pPos;
    if (!findFreeFloorCell(pPos)) {
        throw std::runtime_error("Floor has no free cell to spawn player");
    }
    const int playerChamber = chambers_.chamberOf(pPos);
    at(pPos).setPlayer(std::move(player));
    playerPos_ = pPos;

    Pos sPos;
    if (!findFreeFloorCell(sPos, playerChamber)) {
        throw std::runtime_error("Floor has no free cell to spawn stair");
    }
    at(sPos).setStair(false);
    stairPos_ = sPos;

    if (withBarrierSuite) {
        spawnBarrierSuite();
    }
    spawnTreasures();
    spawnPotions();
    spawnEnemies();
    assignCompass();
}

void Grid::initFloor(char raceCode, bool withBarrierSuite, const std::string &layoutPath) {
    auto player = createPlayer(raceCode);
    if (!player) {
        throw std::invalid_argument("Invalid player race");
    }
    initFloor(std::move(player), withBarrierSuite, layoutPath);
}

void Grid::initFloor(std::unique_ptr<Player> existingPlayer, bool withBarrierSuite,
                     const std::string &layoutPath) {
    clearFloor();
    applyFloorLayout(loadDefaultLayout(layoutPath));
    populateFloor(std::move(existingPlayer), withBarrierSuite);
}

void Grid::loadSymbol(char symbol, Cell &cell, char raceCode,
                      std::unique_ptr<Player> &existingPlayer) {
    if (auto potion = createPotionFromCode(symbol)) {
        cell.setItem(std::move(potion));
        return;
    }
    if (auto treasure = createTreasureFromCode(symbol)) {
        cell.setItem(std::move(treasure));
        return;
    }
    if (symbol == 'B') {
        cell.setItem(std::unique_ptr<Item>(new BarrierSuite(true)));
        return;
    }
    if (symbol == '\\') {
        cell.setStair(false);
        stairPos_ = cell.pos();
        return;
    }
    if (symbol == '@') {
        if (existingPlayer) {
            cell.setPlayer(std::move(existingPlayer));
        } else {
            auto created = createPlayer(raceCode);
            if (!created) {
                throw std::invalid_argument("Invalid player race");
            }
            cell.setPlayer(std::move(created));
        }
        playerPos_ = cell.pos();
        return;
    }
    if (auto enemy = createEnemy(symbol)) {
        if (symbol == 'M' && merchantsHostile_) {
            enemy->setActive(true);
        }
        cell.setEnemy(std::move(enemy));
        enemyPositions_.push_back(cell.pos());
    }
}

void Grid::linkLoadedDragons() {
    for (const Pos &pos : enemyPositions_) {
        Enemy *enemy = at(pos).enemy();
        if (enemy == nullptr || !enemy->guardsHoard()) continue;
        Pos hoardPos;
        if (findAdjacentHoard(pos, hoardPos)) {
            enemy->setHoardPos(hoardPos);
        }
    }
    // Unlock any hoards or barrier suits on a custom map that have no adjacent dragon.
    for (Cell &cell : cells_) {
        Item *item = cell.item();
        if (item == nullptr || !item->isLocked()) continue;
        bool hasDragon = false;
        for (int dr = -1; dr <= 1 && !hasDragon; ++dr) {
            for (int dc = -1; dc <= 1 && !hasDragon; ++dc) {
                if (dr == 0 && dc == 0) continue;
                const Pos neighbor{cell.pos().r + dr, cell.pos().c + dc};
                if (inBounds(neighbor) && at(neighbor).enemy() != nullptr &&
                    at(neighbor).enemy()->guardsHoard()) {
                    hasDragon = true;
                }
            }
        }
        if (!hasDragon) {
            item->unlock();
        }
    }
}

bool Grid::loadFloorFromStream(std::istream &in, char raceCode,
                               std::unique_ptr<Player> *existingPlayer) {
    FloorLines lines;
    if (!readFloorLines(in, lines)) {
        return false;
    }

    clearFloor();
    std::unique_ptr<Player> emptyPlayer;
    std::unique_ptr<Player> &playerSlot = existingPlayer != nullptr ? *existingPlayer : emptyPlayer;
    for (int r = 0; r < kFloorHeight; ++r) {
        const auto &row = lines[static_cast<std::size_t>(r)];
        for (int c = 0; c < kFloorWidth; ++c) {
            const char ch = row[static_cast<std::size_t>(c)];
            const char base = isTerrainChar(ch) ? ch : '.';
            Cell &cell = cells_[cellIndex(r, c)];
            cell.reset(Pos{r, c}, base);
            if (!isTerrainChar(ch)) {
                loadSymbol(ch, cell, raceCode, playerSlot);
            }
        }
    }

    chambers_.build(cells_);
    linkLoadedDragons();
    if (!inBounds(playerPos_)) {
        throw std::runtime_error("Invalid map: missing player spawn '@'.");
    }
    if (!inBounds(stairPos_)) {
        Pos fallbackStair;
        if (findFreeFloorCell(fallbackStair, chambers_.chamberOf(playerPos_))) {
            at(fallbackStair).setStair(false);
            stairPos_ = fallbackStair;
        }
    }
    assignCompass();
    return true;
}

Player *Grid::player() const {
    if (!inBounds(playerPos_)) return nullptr;
    return at(playerPos_).player();
}

std::unique_ptr<Player> Grid::takePlayer() {
    if (!inBounds(playerPos_)) return nullptr;
    auto pc = at(playerPos_).takePlayer();
    playerPos_ = Pos{-1, -1};
    return pc;
}

void Grid::handleMove(Direction dir) {
    const Delta d = directionDelta(dir);
    const Pos next{playerPos_.r + d.dr, playerPos_.c + d.dc};
    if (!inBounds(next)) {
        action_ = "Invalid Direction. ";
        return;
    }

    Cell &target = at(next);
    const CellOccupant occ = target.occupant();
    if (occ == CellOccupant::Empty) {
        target.setPlayer(at(playerPos_).takePlayer());
        playerPos_ = next;

        action_ = "PC moves ";
        action_ += directionName(dir);
        for (int dr = -1; dr <= 1; ++dr) {
            bool noted = false;
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0) continue;
                const Pos adj{next.r + dr, next.c + dc};
                if (!inBounds(adj)) continue;
                const Item *nearby = at(adj).item();
                if (nearby == nullptr) continue;
                if (nearby->kind() == ItemKind::BarrierSuite) {
                    action_ += " and sees Barrier Suit";
                    noted = true;
                    break;
                }
                if (nearby->kind() == ItemKind::Potion) {
                    action_ += " and sees an unknown potion";
                    noted = true;
                    break;
                }
            }
            if (noted) break;
        }
        action_ += ". ";
        return;
    }

    if (occ == CellOccupant::Item) {
        Item *item = target.item();
        if (item->kind() == ItemKind::Potion) {
            action_ = "There is a potion in this direction. ";
            return;
        }
        if (item->isLocked()) {
            action_ = item->useItem(*at(playerPos_).player());
            return;
        }
        action_ = at(playerPos_).player()->use(*item);
        target.takeItem();
        target.setPlayer(at(playerPos_).takePlayer());
        playerPos_ = next;
        return;
    }

    action_ = "Invalid Direction. ";
}

void Grid::handleUsePotion(Direction dir) {
    const Delta d = directionDelta(dir);
    const Pos next{playerPos_.r + d.dr, playerPos_.c + d.dc};
    if (!inBounds(next)) {
        action_ = "Invalid Potion. ";
        return;
    }
    Cell &target = at(next);
    if (target.item() == nullptr || target.item()->kind() != ItemKind::Potion) {
        action_ = "Invalid Potion. ";
        return;
    }
    action_ = at(playerPos_).player()->use(*target.item());
    target.takeItem();
}

void Grid::handleAttack(Direction dir) {
    const Delta d = directionDelta(dir);
    const Pos next{playerPos_.r + d.dr, playerPos_.c + d.dc};
    if (!inBounds(next)) {
        action_ = "Invalid object. ";
        return;
    }
    Cell &target = at(next);
    Enemy *enemy = target.enemy();
    if (enemy == nullptr) {
        action_ = "Invalid object. ";
        return;
    }

    Player *pc = at(playerPos_).player();
    action_ = pc->attack(*enemy);

    if (enemy->symbol() == 'M' && !merchantsHostile_) {
        merchantsHostile_ = true;
        for (const Pos &pos : enemyPositions_) {
            Enemy *other = at(pos).enemy();
            if (other != nullptr && other->symbol() == 'M') {
                other->setActive(true);
            }
        }
        action_ += "Merchants become hostile! ";
    }

    if (enemy->isDead()) {
        if (enemy->dropGold() > 0.0f) {
            pc->addGold(enemy->dropGold());
        }
        if (enemy->guardsHoard() && enemy->hasHoardPos() && inBounds(enemy->hoardPos())) {
            if (Item *hoard = at(enemy->hoardPos()).item()) {
                hoard->unlock();
            }
        }
        const bool hadCompass = enemy->hasCompass();
        const bool dropMerchantHoard = enemy->dropsMerchantHoard();
        target.takeEnemy();

        if (hadCompass) {
            pc->setCompass(true);
            if (inBounds(stairPos_)) {
                at(stairPos_).revealStair();
            }
            action_ += "(Compass found) ";
        }
        if (dropMerchantHoard) {
            target.setItem(std::unique_ptr<Item>(new Treasure(4.0f, false)));
        }
    }
}

void Grid::handleTeleport(const std::string &input) {
    Pos target;
    if (!parseTeleportCoords(input, target)) {
        action_ = "Invalid Teleport. ";
        return;
    }
    Cell &dest = at(target);
    if (dest.occupant() != CellOccupant::Empty) {
        action_ = "Invalid Teleport. ";
        return;
    }
    dest.setPlayer(at(playerPos_).takePlayer());
    playerPos_ = target;
    action_ = "PC teleported. ";
}

bool Grid::playerAction(const std::string &input) {
    if (!isValidCommand(input) || !inBounds(playerPos_)) {
        return false;
    }
    if (input[0] == 'u') {
        handleUsePotion(parseDirection(input.substr(1)));
    } else if (input[0] == 'a') {
        handleAttack(parseDirection(input.substr(1)));
    } else if (input[0] == 't') {
        handleTeleport(input);
    } else {
        handleMove(parseDirection(input));
    }
    return true;
}

void Grid::enemyAction() {
    // Compact dead enemies and sort in canonical row-major scan order.
    enemyPositions_.erase(
        std::remove_if(enemyPositions_.begin(), enemyPositions_.end(),
                       [this](Pos p) { return !inBounds(p) || at(p).enemy() == nullptr; }),
        enemyPositions_.end());
    std::sort(enemyPositions_.begin(), enemyPositions_.end());

    Player *pc = player();
    if (pc == nullptr) return;

    for (Pos &pos : enemyPositions_) {
        Enemy *enemy = at(pos).enemy();
        if (enemy == nullptr || pc->isDead()) continue;

        if (enemy->guardsHoard()) {
            const bool nearHoard =
                enemy->hasHoardPos() &&
                (isAdjacent(enemy->hoardPos(), playerPos_) || enemy->hoardPos() == playerPos_);
            const bool nearDragon = isAdjacent(pos, playerPos_);
            if (nearHoard || (enemy->isActive() && nearDragon)) {
                enemy->setActive(true);
            } else {
                enemy->setActive(false);
            }
        }

        if (enemy->isActive() && isAdjacent(pos, playerPos_)) {
            if (rng_.coinFlip()) {
                action_ += enemy->symbol();
                action_ += " attack misses. ";
            } else {
                action_ += enemy->attack(*pc);
            }
            continue;
        }

        // Move to a valid adjacent floor tile (Dragons stay adjacent to their hoard).
        const Pos moveOrigin =
            (enemy->guardsHoard() && enemy->hasHoardPos()) ? enemy->hoardPos() : pos;
        Pos nextPos;
        if (findAdjacentFreeFloor(moveOrigin, nextPos)) {
            at(nextPos).setEnemy(at(pos).takeEnemy());
            pos = nextPos;
        }
    }
}

bool Grid::update() {
    if (inBounds(playerPos_) && playerPos_ == stairPos_) {
        return true;
    }
    enemyAction();
    return false;
}

} // namespace cc3k
