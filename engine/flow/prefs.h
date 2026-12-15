#pragma once
// The settings of the original's [Prefs] section the menus need to put a race together (Settings in
// src/menus/settings.h; defaults from the function that sets them, 0x42b2d0).
#include <string>

namespace funk {

struct Prefs {
    int race_type = 0;             // 1 = the laps count as well
    int race_length = 5;           // laps
    int computer_vehicle = 4;      // 0 to 3 one car type, 4 all
    int computer_opponents = 3;    // 0 to 3
    int computer_opponents_m = 0;  // computer cars in a race of two humans

    // Reads <game_dir>/RCRacers.ini; what is not there keeps its default.
    static Prefs load(const std::string& game_dir);
};

}  // namespace funk
