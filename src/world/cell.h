#ifndef CC3K_WORLD_CELL_H_
#define CC3K_WORLD_CELL_H_

#include <memory>
#include "actors/enemy.h"
#include "actors/player.h"
#include "core/types.h"
#include "items/item.h"

namespace cc3k {

enum class CellOccupant { Blocked, Empty, Player, Item, Enemy };

class Cell {
    Pos pos_{0, 0};
    char baseTile_ = ' ';
    bool isStair_ = false;
    bool stairRevealed_ = false;
    std::unique_ptr<Player> player_;
    std::unique_ptr<Enemy> enemy_;
    std::unique_ptr<Item> item_;

public:
    Cell() = default;
    Cell(Pos pos, char baseTile);

    void reset(Pos pos, char baseTile);

    Pos pos() const { return pos_; }
    char baseTile() const { return baseTile_; }
    bool isWalkableTile() const;
    bool isChamberFloor() const { return baseTile_ == '.'; }
    bool isFreeFloor() const;

    CellOccupant occupant() const;
    char displayChar() const;

    bool isStair() const { return isStair_; }
    bool isStairRevealed() const { return stairRevealed_; }
    void setStair(bool revealed = false);
    void revealStair();

    Player *player() const { return player_.get(); }
    Enemy *enemy() const { return enemy_.get(); }
    Item *item() const { return item_.get(); }

    void setPlayer(std::unique_ptr<Player> player);
    std::unique_ptr<Player> takePlayer();

    void setEnemy(std::unique_ptr<Enemy> enemy);
    std::unique_ptr<Enemy> takeEnemy();

    void setItem(std::unique_ptr<Item> item);
    std::unique_ptr<Item> takeItem();
};

} // namespace cc3k

#endif
