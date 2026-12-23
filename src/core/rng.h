#ifndef CC3K_CORE_RNG_H_
#define CC3K_CORE_RNG_H_

#include <cstddef>
#include <cstdint>
#include <random>

namespace cc3k {

class Rng {
    std::mt19937 engine_;

public:
    Rng() : engine_(std::random_device{}()) {}
    explicit Rng(std::uint32_t seed) : engine_(seed) {}

    void seed(std::uint32_t value) { engine_.seed(value); }

    int uniformInt(int minInclusive, int maxInclusive) {
        std::uniform_int_distribution<int> dist(minInclusive, maxInclusive);
        return dist(engine_);
    }

    std::size_t uniformIndex(std::size_t count) {
        std::uniform_int_distribution<std::size_t> dist(0, count - 1);
        return dist(engine_);
    }

    bool coinFlip() { return uniformInt(0, 1) == 1; }

    std::mt19937 &engine() { return engine_; }
};

} // namespace cc3k

#endif
