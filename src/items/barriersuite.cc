#include "items/barriersuite.h"

#include "actors/player.h"

namespace cc3k {

BarrierSuite::BarrierSuite(bool locked)
    : Item('B', "Barrier Suit", ItemKind::BarrierSuite), locked_(locked) {}

std::string BarrierSuite::useItem(Player &player) {
    if (locked_) {
        return "The dragon is still alive. ";
    }
    player.setBarrierSuite(true);
    return "PC picks up the Barrier Suit. ";
}

} // namespace cc3k
