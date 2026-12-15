#pragma once
// The random numbers of the game (Random, src/chaos/misc/random.cpp): a 32-bit shift register whose new top bit is the
// parity of some of the low bits. The original seeds it with the time when the program starts, the simulation takes
// the state it is given. Every call site of the simulation steps it in the same order as the original, because the
// sounds and particles that are not built still use up numbers the physics later sees.
#include <cstdint>

namespace funk::sim {

class Random {
public:
    explicit Random(std::uint32_t seed = 0x12345678) : state(seed) {}

    // 0x0044dfa0 Random::Step
    std::uint32_t step() {
        const std::uint32_t s = state;
        state = (((((((s & 0xfffffffe) ^ (s << 1)) << 1) ^ (s & 0xfffffffc)) << 2 ^ (s & 0xfffffff0)) << 2 ^
                  (s & 0xffffffc0))
                     << 25 ^
                 (s & 0x80000000)) |
                (s >> 1);
        return state;
    }

    // The state that step() turns into `after`: the step shifts right by one and sets the top bit from the other
    // bits, so the lost bit 0 is the one whose step gives `after` back. Not in the original.
    static std::uint32_t back(std::uint32_t after) {
        Random r(after << 1);
        r.step();
        return r.state == after ? after << 1 : (after << 1) | 1;
    }

    // 0x0044dfe0 Random::Range
    int range(int min, int max) {
        if (min < max) return static_cast<int>(step() % static_cast<std::uint32_t>(max - min + 1)) + min;
        return min;
    }

    std::uint32_t state;  // 0x00
};

}  // namespace funk::sim
