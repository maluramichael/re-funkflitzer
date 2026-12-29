#pragma once
// The fifteen computer players of a single race and of a cup.
#include <array>

namespace funk {

struct Opponent {
    const char* name;
    int car;  // 1 to 4
    int color;
};

// g_opponents, 0x46a5f8
inline constexpr std::array<Opponent, 15> kOpponents = {{{"Servo", 1, 1},
                                                         {"Ace", 1, 2},
                                                         {"Rayla", 1, 3},
                                                         {"Flash", 1, 4},
                                                         {"Ski", 2, 1},
                                                         {"Tony", 2, 2},
                                                         {"Sarge", 2, 3},
                                                         {"Racer XXL", 3, 1},
                                                         {"Cameron", 3, 2},
                                                         {"Turlo", 3, 3},
                                                         {"CyberFish", 3, 4},
                                                         {"Jaz", 4, 1},
                                                         {"Herb", 4, 2},
                                                         {"Endo", 4, 3},
                                                         {"Louie", 4, 4}}};

}  // namespace funk
