#include "flow/prefs.h"
#include "re/ci_path.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>
#include <vector>

#include "data/inifile.h"

namespace funk {

namespace {

// the keys of [Prefs] as LoadSettings (0x42e830) reads them
std::vector<std::pair<const char*, int Prefs::*>> keys() {
    return {{"EngineVolume", &Prefs::engine_volume},
            {"SoundVolume", &Prefs::sound_volume},
            {"MusicVolume", &Prefs::music_volume},
            {"AnnVolume", &Prefs::announcer_volume},
            {"Ambient", &Prefs::ambient},
            {"Gamma", &Prefs::gamma},
            {"ddmode", &Prefs::resolution},
            {"powerUps", &Prefs::power_ups},
            {"raceType", &Prefs::race_type},
            {"raceLength", &Prefs::race_length},
            {"computerVehicle", &Prefs::computer_vehicle},
            {"computerOpponents", &Prefs::computer_opponents},
            {"computerOpponentsM", &Prefs::computer_opponents_m},
            {"flipView", &Prefs::flip_view},
            {"showNames", &Prefs::show_names},
            {"showMap", &Prefs::show_map},
            {"GamePad", &Prefs::game_pad}};
}

void read_into(Prefs& prefs, const std::string& path) {
    std::ifstream in(re::ci_path(path), std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    IniFile ini;
    std::string error;
    if (bytes.empty() || !ini.parse({bytes.data(), bytes.size()}, error)) return;
    for (const auto& [key, field] : keys()) prefs.*field = ini.get_int("Prefs", key, prefs.*field);
    for (std::size_t i = 0; i < kSavedTuning; ++i) {
        const std::string name = kControlNames[i];
        prefs.tuning[i].dead_spot = ini.get_int("Tuning", name + "DeadSpot", prefs.tuning[i].dead_spot);
        prefs.tuning[i].range = ini.get_int("Tuning", name + "Range", prefs.tuning[i].range);
    }
}

}  // namespace

Prefs Prefs::load(const std::string& game_dir, const std::string& save_dir) {
    Prefs prefs;
    read_into(prefs, game_dir + "/RCRacers.ini");
    if (!save_dir.empty()) read_into(prefs, save_dir + "/RCRacers.ini");
    return prefs;
}

bool Prefs::save(const std::string& save_dir) const {
    if (save_dir.empty()) return false;
    std::error_code ignored;
    std::filesystem::create_directories(save_dir, ignored);
    std::ofstream out(save_dir + "/RCRacers.ini", std::ios::binary);
    out << "[Prefs]\r\n";
    for (const auto& [key, field] : keys()) out << key << '=' << this->*field << "\r\n";
    out << "\r\n[Tuning]\r\n";
    for (std::size_t i = 0; i < kSavedTuning; ++i) {
        out << kControlNames[i] << "DeadSpot=" << tuning[i].dead_spot << "\r\n";
        out << kControlNames[i] << "Range=" << tuning[i].range << "\r\n";
    }
    return static_cast<bool>(out);
}

}  // namespace funk
