#ifndef CC3K_ACTORS_ENEMY_H_
#define CC3K_ACTORS_ENEMY_H_

#include <memory>
#include <string>
#include "core/types.h"

namespace cc3k {

class Player;

class Enemy {
    int hp_;
    int atk_;
    int def_;
    float goldDrop_;
    bool active_;
    bool compass_ = false;
    char symbol_;

protected:
    Enemy(int hp, int atk, int def, float goldDrop, bool active, char symbol);

public:
    virtual ~Enemy() = default;

    int hp() const { return hp_; }
    int atk() const { return atk_; }
    int def() const { return def_; }
    float dropGold() const { return goldDrop_; }
    char symbol() const { return symbol_; }
    bool isDead() const { return hp_ <= 0; }

    bool isActive() const { return active_; }
    void setActive(bool value) { active_ = value; }

    bool hasCompass() const { return compass_; }
    void setCompass(bool value) { compass_ = value; }

    virtual bool guardsHoard() const { return false; }
    virtual bool hasHoardPos() const { return false; }
    virtual Pos hoardPos() const { return Pos{-1, -1}; }
    virtual void setHoardPos(Pos) {}
    virtual bool dropsMerchantHoard() const { return false; }

    std::string attack(Player &player);
    std::string takeDamage(int attackerAtk);
};

class Werewolf : public Enemy {
public:
    Werewolf();
};

class Vampire : public Enemy {
public:
    Vampire();
};

class Goblin : public Enemy {
public:
    Goblin();
};

class Troll : public Enemy {
public:
    Troll();
};

class Phoenix : public Enemy {
public:
    Phoenix();
};

class Merchant : public Enemy {
public:
    Merchant();
    bool dropsMerchantHoard() const override { return true; }
};

class Dragon : public Enemy {
    bool hasHoard_ = false;
    Pos hoardPos_{-1, -1};

public:
    Dragon();
    bool guardsHoard() const override { return true; }
    bool hasHoardPos() const override { return hasHoard_; }
    Pos hoardPos() const override { return hoardPos_; }
    void setHoardPos(Pos pos) override;
};

std::unique_ptr<Enemy> createEnemy(char symbol);

} // namespace cc3k

#endif
