#include "items/potion.h"

#include "actors/player.h"

namespace cc3k {

namespace {

const char *potionName(PotionType type) {
    switch (type) {
    case PotionType::RH: return "RH";
    case PotionType::BA: return "BA";
    case PotionType::BD: return "BD";
    case PotionType::PH: return "PH";
    case PotionType::WA: return "WA";
    case PotionType::WD: return "WD";
    }
    return "RH";
}

} // namespace

Potion::Potion(PotionType type) : Item('P', potionName(type), ItemKind::Potion), type_(type) {}

char Potion::saveCode() const {
    switch (type_) {
    case PotionType::RH: return '0';
    case PotionType::BA: return '1';
    case PotionType::BD: return '2';
    case PotionType::PH: return '3';
    case PotionType::WA: return '4';
    case PotionType::WD: return '5';
    }
    return '0';
}

float Potion::value() const {
    switch (type_) {
    case PotionType::RH: return 10.0f;
    case PotionType::BA: return 11.0f;
    case PotionType::BD: return 12.0f;
    case PotionType::PH: return 13.0f;
    case PotionType::WA: return 14.0f;
    case PotionType::WD: return 15.0f;
    }
    return 10.0f;
}

std::string Potion::useItem(Player &player) {
    const int sign = player.invertsNegativePotions() ? 1 : -1;
    switch (type_) {
    case PotionType::RH: player.changeHP(10); return "PC uses RH. ";
    case PotionType::BA: player.applyAtkBuff(5); return "PC uses BA. ";
    case PotionType::BD: player.applyDefBuff(5); return "PC uses BD. ";
    case PotionType::PH: player.changeHP(10 * sign); return "PC uses PH. ";
    case PotionType::WA: player.applyAtkBuff(5 * sign); return "PC uses WA. ";
    case PotionType::WD: player.applyDefBuff(5 * sign); return "PC uses WD. ";
    }
    return "PC uses potion. ";
}

std::unique_ptr<Item> createPotion(PotionType type) {
    return std::unique_ptr<Item>(new Potion(type));
}

std::unique_ptr<Item> createPotionFromCode(char code) {
    switch (code) {
    case '0': return createPotion(PotionType::RH);
    case '1': return createPotion(PotionType::BA);
    case '2': return createPotion(PotionType::BD);
    case '3': return createPotion(PotionType::PH);
    case '4': return createPotion(PotionType::WA);
    case '5': return createPotion(PotionType::WD);
    default: return nullptr;
    }
}

} // namespace cc3k
