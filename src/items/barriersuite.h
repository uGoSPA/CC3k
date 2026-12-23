#ifndef CC3K_ITEMS_BARRIERSUITE_H_
#define CC3K_ITEMS_BARRIERSUITE_H_

#include <string>
#include "items/item.h"

namespace cc3k {

class BarrierSuite : public Item {
    bool locked_;

public:
    explicit BarrierSuite(bool locked = true);

    bool isLocked() const override { return locked_; }
    void unlock() override { locked_ = false; }
    char saveCode() const override { return 'B'; }
    float value() const override { return 100.0f; }
    std::string useItem(Player &player) override;
};

} // namespace cc3k

#endif
