#include "items/treasure.h"

#include "actors/player.h"

namespace cc3k {

namespace {

std::string treasureName(float value) {
    if (value == 1.0f) return "a normal pile of gold";
    if (value == 2.0f) return "a small hoard of gold";
    if (value == 4.0f) return "a merchant hoard of gold";
    return "a dragon hoard of gold";
}

} // namespace

Treasure::Treasure(float goldValue, bool locked)
    : Item('G', treasureName(goldValue), ItemKind::Treasure), goldValue_(goldValue),
      locked_(locked) {}

char Treasure::saveCode() const {
    const int amount = static_cast<int>(goldValue_);
    switch (amount) {
    case 1: return '6';
    case 2: return '7';
    case 4: return '8';
    default: return '9';
    }
}

std::string Treasure::useItem(Player &player) {
    if (locked_) {
        return "The dragon is still alive. ";
    }
    player.addGold(goldValue_);
    return "PC gets " + std::to_string(static_cast<int>(goldValue_)) + " Gold. ";
}

std::unique_ptr<Item> createTreasureFromCode(char code) {
    switch (code) {
    case '6': return std::unique_ptr<Item>(new Treasure(1.0f, false));
    case '7': return std::unique_ptr<Item>(new Treasure(2.0f, false));
    case '8': return std::unique_ptr<Item>(new Treasure(4.0f, false));
    case '9': return std::unique_ptr<Item>(new Treasure(6.0f, true));
    default: return nullptr;
    }
}

} // namespace cc3k
