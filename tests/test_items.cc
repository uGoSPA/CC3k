#include "actors/player.h"
#include "items/barriersuite.h"
#include "items/potion.h"
#include "items/treasure.h"
#include "test_framework.h"

using namespace cc3k;

TEST(ItemsTest, PotionsAffectHumanAndInvertForElves) {
    Human human;
    human.setHP(100);

    auto rh = createPotion(PotionType::RH);
    EXPECT_EQ(rh->saveCode(), '0');
    human.use(*rh);
    EXPECT_EQ(human.hp(), 110);

    auto ph = createPotion(PotionType::PH);
    EXPECT_EQ(ph->saveCode(), '3');
    human.use(*ph);
    EXPECT_EQ(human.hp(), 100);

    auto wa = createPotion(PotionType::WA);
    auto wd = createPotion(PotionType::WD);
    human.use(*wa);
    human.use(*wd);
    EXPECT_EQ(human.atk(), 15);
    EXPECT_EQ(human.def(), 15);

    // Elves invert PH, WA, WD into positive buffs.
    Elves elf;
    elf.setHP(100);
    elf.use(*ph);
    elf.use(*wa);
    elf.use(*wd);
    EXPECT_EQ(elf.hp(), 110);
    EXPECT_EQ(elf.atk(), 35);
    EXPECT_EQ(elf.def(), 15);
    elf.clearBuffs();
    EXPECT_EQ(elf.atk(), 30);
    EXPECT_EQ(elf.def(), 10);

    // Cover BA, BD, values, save codes, and invalid code factory.
    auto ba = createPotionFromCode('1');
    auto bd = createPotionFromCode('2');
    EXPECT_TRUE(ba != nullptr);
    EXPECT_TRUE(bd != nullptr);
    EXPECT_EQ(ba->saveCode(), '1');
    EXPECT_EQ(bd->saveCode(), '2');
    EXPECT_NEAR(rh->value(), 10.0f, 1e-5);
    EXPECT_NEAR(ba->value(), 11.0f, 1e-5);
    EXPECT_NEAR(bd->value(), 12.0f, 1e-5);
    EXPECT_NEAR(ph->value(), 13.0f, 1e-5);
    EXPECT_NEAR(wa->value(), 14.0f, 1e-5);
    EXPECT_NEAR(wd->value(), 15.0f, 1e-5);
    EXPECT_EQ(ba->name(), std::string("BA"));
    EXPECT_EQ(bd->name(), std::string("BD"));
    human.use(*ba);
    human.use(*bd);
    EXPECT_EQ(human.atk(), 20);
    EXPECT_EQ(human.def(), 20);
    EXPECT_TRUE(createPotionFromCode('9') == nullptr);
}

TEST(ItemsTest, TreasureLockingAndSaveCodes) {
    Human pc;
    auto normal = createTreasureFromCode('6');
    auto small = createTreasureFromCode('7');
    auto merchant = createTreasureFromCode('8');
    auto dragonHoard = createTreasureFromCode('9');

    EXPECT_EQ(normal->saveCode(), '6');
    EXPECT_EQ(small->saveCode(), '7');
    EXPECT_EQ(merchant->saveCode(), '8');
    EXPECT_EQ(dragonHoard->saveCode(), '9');

    EXPECT_TRUE(dragonHoard->isLocked());
    EXPECT_CONTAINS(pc.use(*dragonHoard), "dragon is still alive");
    EXPECT_NEAR(pc.gold(), 0.0f, 1e-5);

    dragonHoard->unlock();
    EXPECT_FALSE(dragonHoard->isLocked());
    pc.use(*dragonHoard);
    EXPECT_NEAR(pc.gold(), 6.0f, 1e-5);
}

TEST(ItemsTest, BarrierSuiteLockAndUnlock) {
    Human pc;
    BarrierSuite suit(true);

    EXPECT_EQ(suit.saveCode(), 'B');
    EXPECT_NEAR(suit.value(), 100.0f, 1e-5);
    EXPECT_EQ(suit.name(), std::string("Barrier Suit"));
    EXPECT_TRUE(suit.isLocked());
    EXPECT_CONTAINS(pc.use(suit), "dragon is still alive");
    EXPECT_FALSE(pc.hasBarrierSuite());

    suit.unlock();
    EXPECT_FALSE(suit.isLocked());
    pc.use(suit);
    EXPECT_TRUE(pc.hasBarrierSuite());

    EXPECT_TRUE(createTreasureFromCode('x') == nullptr);
}
