#include "core/settings.h"
#include "core/folders.h"
#include "re/ci_path.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

namespace funk {
namespace {

constexpr char kSection[] = "display";
constexpr char kSoundSection[] = "sound";

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r");
    if (b == std::string::npos) return "";
    const auto e = s.find_last_not_of(" \t\r");
    return s.substr(b, e - b + 1);
}

std::vector<std::string> lines_of(std::istream& in) {
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) lines.push_back(line);
    return lines;
}

std::vector<std::string> read_lines(const std::string& path) {
    std::ifstream in(re::ci_path(path));
    return lines_of(in);
}

// Section name of a "[name]" line, empty otherwise.
std::string section_of(const std::string& line) {
    const std::string t = trim(line);
    return t.size() > 2 && t.front() == '[' && t.back() == ']' ? trim(t.substr(1, t.size() - 2)) : "";
}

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

Settings settings_of(const std::vector<std::string>& lines) {
    Settings s;
    std::string section;
    for (const std::string& line : lines) {
        const std::string name = section_of(line);
        if (!name.empty()) {
            section = name;
            continue;
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        if (section == kSection) apply(s, trim(line.substr(0, eq)), trim(line.substr(eq + 1)));
        if (section == kSoundSection) apply_sound(s.sound, trim(line.substr(0, eq)), trim(line.substr(eq + 1)));
    }
    return s;
}

}  // namespace

std::string load_launcher_game(const std::string& path) {
    std::string section;
    for (const std::string& line : read_lines(path)) {
        const std::string name = section_of(line);
        if (!name.empty()) section = name;
        const auto eq = line.find('=');
        if (section == "launcher" && eq != std::string::npos && trim(line.substr(0, eq)) == "game")
            return utf8_from_system_ansi(trim(line.substr(eq + 1)));
    }
    return "";
}

Settings load_settings(const std::string& path) {
    return settings_of(read_lines(path));
}

Settings parse_settings(const std::string& text) {
    std::istringstream in(text);
    return settings_of(lines_of(in));
}

std::vector<SettingLine> setting_lines(const Settings& settings) {
    std::vector<SettingLine> out;
    for (const auto& v : known_values(settings)) out.push_back({kSection, v.first, v.second});
    for (const auto& v : sound_values(settings)) out.push_back({kSoundSection, v.first, v.second});
    return out;
}

namespace {

// The lines of the file with the keys of `values` written into `kind`; other lines stay as they are.
std::string merge_section(const std::vector<std::string>& lines, const std::string& kind, const Values& values) {
    std::vector<bool> written(values.size(), false);
    std::ostringstream out;
    std::string section;
    bool seen = false;
    // the keys not yet written go to the end of the section
    auto flush = [&] {
        for (std::size_t i = 0; i < values.size(); ++i)
            if (!written[i]) out << values[i].first << " = " << values[i].second << "\n";
        written.assign(values.size(), true);
    };
    for (const std::string& line : lines) {
        const std::string name = section_of(line);
        if (!name.empty()) {
            if (section == kind) flush();
            section = name;
            seen = seen || name == kind;
            out << line << "\n";
            continue;
        }
        const auto eq = line.find('=');
        if (section == kind && eq != std::string::npos) {
            const std::string key = trim(line.substr(0, eq));
            bool known = false;
            for (std::size_t i = 0; i < values.size(); ++i) {
                if (values[i].first != key) continue;
                known = true;
                if (!written[i]) out << key << " = " << values[i].second << "\n";
                written[i] = true;
            }
            if (known) continue;
        }
        out << line << "\n";
    }
    if (section == kind) flush();
    if (!seen) {
        out << "[" << kind << "]\n";
        flush();
    }
    return out.str();
}

}  // namespace

bool save_settings(const std::string& path, const Settings& settings) {
    const std::string display = merge_section(read_lines(path), kSection, known_values(settings));
    std::vector<std::string> lines;
    std::istringstream in(display);
    for (std::string line; std::getline(in, line);) lines.push_back(line);
    std::ofstream file(path, std::ios::trunc);
    file << merge_section(lines, kSoundSection, sound_values(settings));
    return static_cast<bool>(file);
}

}  // namespace funk
