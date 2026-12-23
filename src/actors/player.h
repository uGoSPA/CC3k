#ifndef CC3K_ACTORS_PLAYER_H_
#define CC3K_ACTORS_PLAYER_H_

#include <memory>
#include <string>

namespace cc3k {

class Enemy;
class Item;

class Player {
    int hp_;
    int maxHp_;
    int baseAtk_;
    int baseDef_;
    int atkBuff_ = 0;
    int defBuff_ = 0;
    float gold_ = 0.0f;
    std::string race_;
    bool compass_ = false;
    bool barrierSuite_ = false;

protected:
    Player(int hp, int atk, int def, std::string race);

public:
    virtual ~Player() = default;

    int hp() const { return hp_; }
    int maxHp() const { return maxHp_; }
    int atk() const;
    int def() const;
    int baseAtk() const { return baseAtk_; }
    int baseDef() const { return baseDef_; }
    float gold() const { return gold_; }
    const std::string &race() const { return race_; }
    bool isDead() const { return hp_ <= 0; }

    bool hasCompass() const { return compass_; }
    void setCompass(bool value) { compass_ = value; }
    bool hasBarrierSuite() const { return barrierSuite_; }
    void setBarrierSuite(bool value) { barrierSuite_ = value; }

    void setHP(int value);
    void setAtk(int value);
    void setDef(int value);
    void setGold(float value) { gold_ = value; }

    void changeHP(int delta);
    void applyAtkBuff(int delta) { atkBuff_ += delta; }
    void applyDefBuff(int delta) { defBuff_ += delta; }
    void clearBuffs();

    virtual void addGold(float amount) { gold_ += amount; }
    virtual bool invertsNegativePotions() const { return false; }

    std::string attack(Enemy &enemy);
    std::string takeDamage(int attackerAtk, char attackerSymbol);
    std::string use(Item &item);
};

class Human : public Player {
public:
    Human();
};

class Dwarf : public Player {
public:
    Dwarf();
    void addGold(float amount) override;
};

class Elves : public Player {
public:
    Elves();
    bool invertsNegativePotions() const override { return true; }
};

class Orc : public Player {
public:
    Orc();
    void addGold(float amount) override;
};

std::unique_ptr<Player> createPlayer(char raceCode);

} // namespace cc3k

#endif
