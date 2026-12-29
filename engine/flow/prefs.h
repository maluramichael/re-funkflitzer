#pragma once
// The settings of the original's [Prefs] section (Settings in src/menus/settings.h): what the option pages change and
// the race and the menus read. Defaults are SetDefaultSettings (0x42ef50).
#include <string>

namespace funk {

struct Prefs {
    int race_type = 0;             // 1 = the laps count as well
    int race_length = 5;           // laps
    int computer_vehicle = 4;      // 0 to 3 one car type, 4 all
    int computer_opponents = 3;    // 0 to 3
    int computer_opponents_m = 0;  // computer cars in a race of two humans
    int power_ups = 1;             // boxes on the track
    int show_names = 1;            // the names over the cars
    int flip_view = 1;           // race of two humans: player 1 has the right side; kept for the file, one view so far
    int show_map = 1;            // the track map in the race; the original toggles it in the window menu
    int ambient = 0;             // the second choice of the graphics page (m_ambient)
    int resolution = 0x2580320;  // ddmode: width in the low, height in the high word; the engine has its own size
    int gamma = 50;
    int engine_volume = 100;
    int sound_volume = 100;
    int music_volume = 50;
    int announcer_volume = 100;

    // Reads <game_dir>/RCRacers.ini, then what the option pages saved into <save_dir>/RCRacers.ini; what is not there
    // keeps its default.
    static Prefs load(const std::string& game_dir, const std::string& save_dir = "");
    // SaveSettings (0x42ebf0): the [Prefs] section of <save_dir>/RCRacers.ini. The game's own file stays as it is.
    // false without a save folder or on a write error.
    bool save(const std::string& save_dir) const;
};

}  // namespace funk
