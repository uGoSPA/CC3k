#ifndef CC3K_ITEMS_ITEM_H_
#define CC3K_ITEMS_ITEM_H_

#include <string>

namespace cc3k {

class Player;

enum class ItemKind { Potion, Treasure, BarrierSuite };

class Item {
    char displayChar_;
    std::string name_;
    ItemKind kind_;

public:
    Item(char displayChar, std::string name, ItemKind kind)
        : displayChar_(displayChar), name_(std::move(name)), kind_(kind) {}
    virtual ~Item() = default;

    char displayChar() const { return displayChar_; }
    const std::string &name() const { return name_; }
    ItemKind kind() const { return kind_; }

    virtual bool isLocked() const { return false; }
    virtual void unlock() {}
    virtual char saveCode() const = 0;
    virtual float value() const = 0;
    virtual std::string useItem(Player &player) = 0;
};

} // namespace cc3k

#endif
