#include "core/settings.h"
#include "core/folders.h"
#include "re/ci_path.h"
#include "re/ini.h"

#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

namespace funk {
namespace {

constexpr char kSection[] = "display";
constexpr char kSoundSection[] = "sound";

using Values = std::vector<std::pair<std::string, std::string>>;

Values sound_values(const Settings& s) {
    return {{"sound_volume", std::to_string(s.sound.sound)},
            {"engine_volume", std::to_string(s.sound.engine)},
            {"announcer_volume", std::to_string(s.sound.announcer)},
            {"music_volume", std::to_string(s.sound.music)}};
}

Values known_values(const Settings& s) {
    char zoom[32];
    std::snprintf(zoom, sizeof(zoom), "%g", s.display.zoom);
    return {{"window", to_string(s.display.mode)},
            {"width", std::to_string(s.display.width)},
            {"height", std::to_string(s.display.height)},
            {"renderer", s.display.renderer},
            {"vsync", s.display.vsync ? "1" : "0"},
            {"zoom", zoom},
            {"borders", s.display.blur_borders ? "blur" : "black"},
            {re::perf::kLevelKey, re::perf::kLevelNames[static_cast<int>(s.display.performance)]},
            {re::perf::kCornerKey, re::perf::kCornerNames[static_cast<int>(s.display.performance_corner)]},
            {"skip_intro", s.skip_intro ? "1" : "0"},
            {"original", s.original ? "1" : "0"},
            {"menu_key", s.menu_key},
            {"cheats", s.cheats ? "1" : "0"}};
}

void apply_sound(SoundSettings& s, const std::string& key, const std::string& value) {
    char* end = nullptr;
    const long v = std::strtol(value.c_str(), &end, 10);
    if (*end != '\0' || v < 0 || v > 100) return;
    const int percent = static_cast<int>(v);
    if (key == "sound_volume") {
        s.sound = percent;
    } else if (key == "engine_volume") {
        s.engine = percent;
    } else if (key == "announcer_volume") {
        s.announcer = percent;
    } else if (key == "music_volume") {
        s.music = percent;
    }
}

void apply(Settings& s, const std::string& key, const std::string& value) {
    DisplaySettings& d = s.display;
    char* end = nullptr;
    if (key == "skip_intro") {
        s.skip_intro = value != "0";
    } else if (key == "original") {
        s.original = value != "0";
    } else if (key == "cheats") {
        s.cheats = value != "0";
    } else if (key == "menu_key") {
        for (int i = 1; i <= 12; ++i)
            if (value == "F" + std::to_string(i)) s.menu_key = value;
    } else if (key == "window") {
        parse_window_mode(value, d.mode);
    } else if (key == "width" || key == "height") {
        const long v = std::strtol(value.c_str(), &end, 10);
        if (*end == '\0' && v >= 320 && v <= 16384) (key == "width" ? d.width : d.height) = static_cast<int>(v);
    } else if (key == "renderer") {
        if (value == "auto" || value == "d3d9" || value == "gdi") d.renderer = value;
    } else if (key == "vsync") {
        d.vsync = value != "0";
    } else if (key == "borders") {
        if (value == "blur" || value == "black") d.blur_borders = value == "blur";
    } else if (key == "performance_display") {
        d.performance = re::perf::level_from(value);
    } else if (key == "performance_corner") {
        d.performance_corner = re::perf::corner_from(value);
    } else if (key == "zoom") {
        const float v = std::strtof(value.c_str(), &end);
        if (*end == '\0' && v >= 0.25f && v <= 8.0f) d.zoom = v;
    }
}

}  // namespace

const char* to_string(WindowMode mode) {
    return mode == WindowMode::Borderless ? "borderless" : "windowed";
}

bool parse_window_mode(const std::string& text, WindowMode& mode) {
    if (text == "windowed") {
        mode = WindowMode::Windowed;
    } else if (text == "borderless" || text == "fullscreen") {
        mode = WindowMode::Borderless;  // fullscreen is borderless on the desktop, no mode switch
    } else {
        return false;
    }
    return true;
}

namespace {

Settings settings_of(const re::IniFile& ini) {
    Settings s;
    for (const SettingLine& line : setting_lines(Settings{})) {
        const auto value = ini.get(line.section, line.key);
        if (!value) continue;
        if (line.section == kSection) apply(s, line.key, *value);
        if (line.section == kSoundSection) apply_sound(s.sound, line.key, *value);
    }
    return s;
}

// A missing file reads as an empty one. ci_path: a file the player spelled differently is found on Linux too.
re::IniFile read_ini(const std::string& path) {
    re::IniFile ini;
    ini.load(re::ci_path(path));
    return ini;
}

}  // namespace

std::string load_launcher_game(const std::string& path) {
    return utf8_from_system_ansi(read_ini(path).get("launcher", "game").value_or(""));
}

Settings load_settings(const std::string& path) {
    return settings_of(read_ini(path));
}

Settings parse_settings(const std::string& text) {
    re::IniFile ini;
    ini.parse(text);
    return settings_of(ini);
}

std::vector<SettingLine> setting_lines(const Settings& settings) {
    std::vector<SettingLine> out;
    for (const auto& v : known_values(settings)) out.push_back({kSection, v.first, v.second});
    for (const auto& v : sound_values(settings)) out.push_back({kSoundSection, v.first, v.second});
    return out;
}

bool save_settings(const std::string& path, const Settings& settings) {
    re::IniFile ini = read_ini(path);
    for (const SettingLine& line : setting_lines(settings)) ini.set(line.section, line.key, line.value);
    return ini.save(path);
}

}  // namespace funk
