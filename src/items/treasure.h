#ifndef CC3K_ITEMS_TREASURE_H_
#define CC3K_ITEMS_TREASURE_H_

#include <memory>
#include <string>
#include "items/item.h"

namespace cc3k {

class Treasure : public Item {
    float goldValue_;
    bool locked_;

public:
    explicit Treasure(float goldValue, bool locked = false);

    bool isLocked() const override { return locked_; }
    void unlock() override { locked_ = false; }
    char saveCode() const override;
    float value() const override { return goldValue_; }
    std::string useItem(Player &player) override;
};

std::unique_ptr<Item> createTreasureFromCode(char code);

} // namespace cc3k

#endif
