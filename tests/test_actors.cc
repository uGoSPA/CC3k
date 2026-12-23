#include "actors/enemy.h"
#include "actors/player.h"
#include "test_framework.h"

using namespace cc3k;

TEST(ActorsTest, PlayerRacesAndGoldMultipliers) {
    auto human = createPlayer('h');
    EXPECT_TRUE(human != nullptr);
    EXPECT_EQ(human->race(), std::string("Human"));
    EXPECT_EQ(human->hp(), 140);
    EXPECT_EQ(human->atk(), 20);
    EXPECT_EQ(human->def(), 20);
    human->addGold(3.0f);
    EXPECT_NEAR(human->gold(), 3.0f, 1e-5);

    auto dwarf = createPlayer('D');
    EXPECT_TRUE(dwarf != nullptr);
    EXPECT_EQ(dwarf->race(), std::string("Dwarf"));
    EXPECT_EQ(dwarf->hp(), 100);
    EXPECT_EQ(dwarf->atk(), 20);
    EXPECT_EQ(dwarf->def(), 30);
    dwarf->addGold(3.0f);
    EXPECT_NEAR(dwarf->gold(), 6.0f, 1e-5);

    auto elf = createPlayer('e');
    EXPECT_TRUE(elf != nullptr);
    EXPECT_EQ(elf->race(), std::string("Elves"));
    EXPECT_TRUE(elf->invertsNegativePotions());

    auto orc = createPlayer('O');
    EXPECT_TRUE(orc != nullptr);
    EXPECT_EQ(orc->race(), std::string("Orc"));
    EXPECT_EQ(orc->hp(), 180);
    orc->addGold(3.0f);
    EXPECT_NEAR(orc->gold(), 1.5f, 1e-5);

    EXPECT_TRUE(createPlayer('z') == nullptr);
}

TEST(ActorsTest, BuffClampingAndExactClearBuffs) {
    Human pc;
    // Stack debuffs well below zero so effective Atk/Def clamp to 0.
    for (int i = 0; i < 6; ++i) {
        pc.applyAtkBuff(-5);
        pc.applyDefBuff(-5);
    }
    EXPECT_EQ(pc.atk(), 0);
    EXPECT_EQ(pc.def(), 0);

    // Clearing buffs must restore exact base stats (not drift upward!).
    pc.clearBuffs();
    EXPECT_EQ(pc.atk(), 20);
    EXPECT_EQ(pc.def(), 20);
}

TEST(ActorsTest, CombatDamageAndBarrierSuiteHalving) {
    Human pc;
    Werewolf wolf; // 120 HP, 30 Atk, 5 Def

    // PC deals ceil(100 / 105 * 20) = ceil(19.047...) = 20 damage
    const std::string hitMsg = pc.attack(wolf);
    EXPECT_EQ(wolf.hp(), 100);
    EXPECT_CONTAINS(hitMsg, "PC deals 20 damage to W (100 HP).");

    // Wolf deals ceil(100 / 120 * 30) = 25 damage without Barrier Suite
    const std::string dmgMsg = wolf.attack(pc);
    EXPECT_EQ(pc.hp(), 115);
    EXPECT_CONTAINS(dmgMsg, "W deals 25 damage to PC.");

    // With Barrier Suite, damage is ceil(25 / 2) = 13
    pc.setBarrierSuite(true);
    wolf.attack(pc);
    EXPECT_EQ(pc.hp(), 102);
}

TEST(ActorsTest, EnemyFactoriesAndProperties) {
    auto m = createEnemy('M');
    EXPECT_TRUE(m != nullptr);
    EXPECT_FALSE(m->isActive());
    EXPECT_TRUE(m->dropsMerchantHoard());
    EXPECT_NEAR(m->dropGold(), 0.0f, 1e-5);

    auto d = createEnemy('D');
    EXPECT_TRUE(d != nullptr);
    EXPECT_TRUE(d->guardsHoard());
    EXPECT_FALSE(d->hasHoardPos());
    d->setHoardPos(Pos{5, 10});
    EXPECT_TRUE(d->hasHoardPos());
    EXPECT_EQ(d->hoardPos().r, 5);
    EXPECT_EQ(d->hoardPos().c, 10);

    EXPECT_TRUE(createEnemy('?') == nullptr);

    // Base Enemy defaults on a non-dragon enemy.
    auto goblin = createEnemy('N');
    EXPECT_TRUE(goblin != nullptr);
    EXPECT_FALSE(goblin->guardsHoard());
    EXPECT_FALSE(goblin->hasHoardPos());
    EXPECT_EQ(goblin->hoardPos().r, -1);
    goblin->setHoardPos(Pos{1, 1});
    EXPECT_FALSE(goblin->hasHoardPos());
    EXPECT_EQ(goblin->atk(), 5);
    EXPECT_EQ(goblin->def(), 10);
    EXPECT_FALSE(goblin->isDead());

    // Remaining Player accessors & HP clamping.
    Human pc;
    EXPECT_EQ(pc.maxHp(), 140);
    EXPECT_EQ(pc.baseAtk(), 20);
    EXPECT_EQ(pc.baseDef(), 20);
    EXPECT_FALSE(pc.hasCompass());
    pc.setCompass(true);
    EXPECT_TRUE(pc.hasCompass());
    pc.changeHP(50);
    EXPECT_EQ(pc.hp(), 140);
    pc.changeHP(-500);
    EXPECT_EQ(pc.hp(), 0);
    EXPECT_TRUE(pc.isDead());
}
