#include "flow/prefs.h"

#include <fstream>
#include <iterator>
#include <vector>

#include "data/inifile.h"

namespace funk {

Prefs Prefs::load(const std::string& game_dir) {
    Prefs prefs;
    std::ifstream in(game_dir + "/RCRacers.ini", std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    IniFile ini;
    std::string error;
    if (bytes.empty() || !ini.parse({bytes.data(), bytes.size()}, error)) return prefs;
    prefs.race_type = ini.get_int("Prefs", "raceType", prefs.race_type);
    prefs.race_length = ini.get_int("Prefs", "raceLength", prefs.race_length);
    prefs.computer_vehicle = ini.get_int("Prefs", "computerVehicle", prefs.computer_vehicle);
    prefs.computer_opponents = ini.get_int("Prefs", "computerOpponents", prefs.computer_opponents);
    prefs.computer_opponents_m = ini.get_int("Prefs", "computerOpponentsM", prefs.computer_opponents_m);
    return prefs;
}

}  // namespace funk
