#include "actors/player.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include "actors/enemy.h"
#include "items/item.h"

namespace cc3k {

Player::Player(int hp, int atk, int def, std::string race)
    : hp_(hp), maxHp_(hp), baseAtk_(atk), baseDef_(def), race_(std::move(race)) {}

int Player::atk() const {
    return std::max(0, baseAtk_ + atkBuff_);
}

int Player::def() const {
    return std::max(0, baseDef_ + defBuff_);
}

void Player::setHP(int value) {
    hp_ = std::max(0, std::min(value, maxHp_));
}

void Player::setAtk(int value) {
    baseAtk_ = std::max(0, value);
    atkBuff_ = 0;
}

void Player::setDef(int value) {
    baseDef_ = std::max(0, value);
    defBuff_ = 0;
}

void Player::changeHP(int delta) {
    hp_ = std::max(0, std::min(hp_ + delta, maxHp_));
}

void Player::clearBuffs() {
    atkBuff_ = 0;
    defBuff_ = 0;
}

std::string Player::attack(Enemy &enemy) {
    return enemy.takeDamage(atk());
}

std::string Player::takeDamage(int attackerAtk, char attackerSymbol) {
    const double scale = 100.0 / (100.0 + static_cast<double>(def()));
    double rawDamage = std::ceil(scale * static_cast<double>(attackerAtk));
    if (barrierSuite_) {
        rawDamage = std::ceil(rawDamage / 2.0);
    }
    const int damage = static_cast<int>(rawDamage);
    hp_ = std::max(0, hp_ - damage);

    std::string msg;
    msg += attackerSymbol;
    msg += " deals ";
    msg += std::to_string(damage);
    msg += " damage to PC. ";
    return msg;
}

std::string Player::use(Item &item) {
    return item.useItem(*this);
}

Human::Human() : Player(140, 20, 20, "Human") {}

Dwarf::Dwarf() : Player(100, 20, 30, "Dwarf") {}

void Dwarf::addGold(float amount) {
    Player::addGold(amount * 2.0f);
}

Elves::Elves() : Player(140, 30, 10, "Elves") {}

Orc::Orc() : Player(180, 30, 25, "Orc") {}

void Orc::addGold(float amount) {
    Player::addGold(amount / 2.0f);
}

std::unique_ptr<Player> createPlayer(char raceCode) {
    switch (static_cast<char>(std::tolower(static_cast<unsigned char>(raceCode)))) {
    case 'h': return std::unique_ptr<Player>(new Human());
    case 'd': return std::unique_ptr<Player>(new Dwarf());
    case 'e': return std::unique_ptr<Player>(new Elves());
    case 'o': return std::unique_ptr<Player>(new Orc());
    default: return nullptr;
    }
}

} // namespace cc3k
