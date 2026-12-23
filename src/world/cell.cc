#include "world/cell.h"

namespace cc3k {

Cell::Cell(Pos pos, char baseTile) : pos_(pos), baseTile_(baseTile) {}

void Cell::reset(Pos pos, char baseTile) {
    pos_ = pos;
    baseTile_ = baseTile;
    isStair_ = false;
    stairRevealed_ = false;
    player_.reset();
    enemy_.reset();
    item_.reset();
}

bool Cell::isWalkableTile() const {
    return baseTile_ == '.' || baseTile_ == '+' || baseTile_ == '#';
}

bool Cell::isFreeFloor() const {
    return baseTile_ == '.' && !player_ && !enemy_ && !item_ && !isStair_;
}

CellOccupant Cell::occupant() const {
    if (player_) return CellOccupant::Player;
    if (enemy_) return CellOccupant::Enemy;
    if (item_) return CellOccupant::Item;
    return isWalkableTile() ? CellOccupant::Empty : CellOccupant::Blocked;
}

char Cell::displayChar() const {
    if (player_) return '@';
    if (enemy_) return enemy_->symbol();
    if (item_) return item_->displayChar();
    if (isStair_ && stairRevealed_) return '\\';
    return baseTile_;
}

void Cell::setStair(bool revealed) {
    isStair_ = true;
    stairRevealed_ = revealed;
}

void Cell::revealStair() {
    if (isStair_) {
        stairRevealed_ = true;
    }
}

void Cell::setPlayer(std::unique_ptr<Player> player) {
    player_ = std::move(player);
}

std::unique_ptr<Player> Cell::takePlayer() {
    return std::move(player_);
}

void Cell::setEnemy(std::unique_ptr<Enemy> enemy) {
    enemy_ = std::move(enemy);
}

std::unique_ptr<Enemy> Cell::takeEnemy() {
    return std::move(enemy_);
}

void Cell::setItem(std::unique_ptr<Item> item) {
    item_ = std::move(item);
}

std::unique_ptr<Item> Cell::takeItem() {
    return std::move(item_);
}

} // namespace cc3k
