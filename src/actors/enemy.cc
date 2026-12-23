#include "actors/enemy.h"

#include <algorithm>
#include <cmath>
#include "actors/player.h"

namespace cc3k {

Enemy::Enemy(int hp, int atk, int def, float goldDrop, bool active, char symbol)
    : hp_(hp), atk_(atk), def_(def), goldDrop_(goldDrop), active_(active), symbol_(symbol) {}

std::string Enemy::attack(Player &player) {
    return player.takeDamage(atk_, symbol_);
}

std::string Enemy::takeDamage(int attackerAtk) {
    const double scale = 100.0 / (100.0 + static_cast<double>(def_));
    const int damage = static_cast<int>(std::ceil(scale * static_cast<double>(attackerAtk)));
    hp_ = std::max(0, hp_ - damage);

    if (hp_ <= 0) {
        std::string msg = "PC has slain a ";
        msg += symbol_;
        msg += ". ";
        return msg;
    }

    std::string msg = "PC deals ";
    msg += std::to_string(damage);
    msg += " damage to ";
    msg += symbol_;
    msg += " (";
    msg += std::to_string(hp_);
    msg += " HP). ";
    return msg;
}

Werewolf::Werewolf() : Enemy(120, 30, 5, 1.0f, true, 'W') {}

Vampire::Vampire() : Enemy(50, 25, 25, 1.0f, true, 'V') {}

Goblin::Goblin() : Enemy(70, 5, 10, 1.0f, true, 'N') {}

Troll::Troll() : Enemy(120, 25, 15, 1.0f, true, 'T') {}

Phoenix::Phoenix() : Enemy(50, 35, 20, 1.0f, true, 'X') {}

Merchant::Merchant() : Enemy(30, 70, 5, 0.0f, false, 'M') {}

Dragon::Dragon() : Enemy(150, 20, 20, 0.0f, false, 'D') {}

void Dragon::setHoardPos(Pos pos) {
    hasHoard_ = true;
    hoardPos_ = pos;
}

std::unique_ptr<Enemy> createEnemy(char symbol) {
    switch (symbol) {
    case 'W': return std::unique_ptr<Enemy>(new Werewolf());
    case 'V': return std::unique_ptr<Enemy>(new Vampire());
    case 'N': return std::unique_ptr<Enemy>(new Goblin());
    case 'T': return std::unique_ptr<Enemy>(new Troll());
    case 'X': return std::unique_ptr<Enemy>(new Phoenix());
    case 'M': return std::unique_ptr<Enemy>(new Merchant());
    case 'D': return std::unique_ptr<Enemy>(new Dragon());
    default: return nullptr;
    }
}

} // namespace cc3k
