#pragma once
// funkflitzer.ini next to the exe. Order: command line before ini before default. Unattended runs (-shot, -quit,
// background mode) do not read it. Writing keeps every line it does not know.
#include <string>
#include <vector>

#include "re/perf.h"
#include "re/settings_keys.h"

namespace funk {

enum class WindowMode { Windowed, Borderless };

struct DisplaySettings {
    WindowMode mode = WindowMode::Windowed;
    int width = 1920;  // client area in windowed mode
    int height = 1080;
    std::string renderer = "auto";  // auto, d3d9, gdi
    bool vsync = true;
    float zoom = 1.0f;         // 1 = the race view at the original's scale; larger shows less of the track, bigger
    bool blur_borders = true;  // borders = blur|black: around the menus
    // The performance display (ui/performance.h): performance_display and performance_corner.
    re::perf::Level performance = re::perf::kDefaultLevel;
    re::perf::Corner performance_corner = re::perf::kDefaultCorner;
};

// Percent, 0 to 100, as the sliders of the options menu (g_prefs.m_soundVolume and the others). The original starts
// with music 50 and the rest 100. Music is 70 here: the music files are played by the engine's own mixer next to the
// effects, not by the CD drive with its own volume, so it needs the room (reasoning, not measured).
struct SoundSettings {
    int sound = 100;      // menu effects; in a race the effects always play at full device volume (PlayEffect)
    int engine = 100;     // engine sounds in a race
    int announcer = 100;  // the voice lines in a race
    int music = 70;
    int master = 100;  // scales the whole mix, the original has no such slider
};

// The [sound] keys of the releases 0.1.0 to 0.3.0: still read, a save writes the name of today.
inline constexpr re::settings::OldKey kRenamedKeys[] = {
    {"sound_volume", re::settings::kVolumeKeys[2]},
    {"announcer_volume", re::settings::kVolumeKeys[3]},
};

struct Settings {
    DisplaySettings display;
    SoundSettings sound;
    // "skip the intro films": the menus start without the logos and Intro.avi. On by default.
    bool skip_intro = true;
    // original mode: everything the engine adds is off (the films play, no gamepad); the picture still scales.
    bool original = false;
    // The F10 menu (ui/internal_menu.h): its key, "F1" to "F12", and whether it has the teleporter for testers.
    std::string menu_key = "F10";
    bool cheats = false;
};

// Missing file or keys keep the defaults; unreadable values too.
Settings load_settings(const std::string& path);
// The same from the text of such a file.
Settings parse_settings(const std::string& text);
// Every key save_settings writes, with its section and the value of `settings` as it stands in the file.
struct SettingLine {
    std::string section, key, value;
};
std::vector<SettingLine> setting_lines(const Settings& settings);
// Writes the known keys into their section and keeps all other lines. false on a write error.
bool save_settings(const std::string& path, const Settings& settings);

// The folder of the game as the setup and the launcher keep it ([launcher] game), "" if there is none.
std::string load_launcher_game(const std::string& path);
const char* to_string(WindowMode mode);
bool parse_window_mode(const std::string& text, WindowMode& mode);

}  // namespace funk
