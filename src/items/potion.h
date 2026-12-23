#ifndef CC3K_ITEMS_POTION_H_
#define CC3K_ITEMS_POTION_H_

#include <memory>
#include <string>
#include "items/item.h"

namespace cc3k {

enum class PotionType { RH, BA, BD, PH, WA, WD };

class Potion : public Item {
    PotionType type_;

public:
    explicit Potion(PotionType type);

    PotionType potionType() const { return type_; }
    char saveCode() const override;
    float value() const override;
    std::string useItem(Player &player) override;
};

std::unique_ptr<Item> createPotion(PotionType type);
std::unique_ptr<Item> createPotionFromCode(char code);

} // namespace cc3k

#endif
