#include "core/settings.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

namespace funk {
namespace {

constexpr char kSection[] = "display";

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r");
    if (b == std::string::npos) return "";
    const auto e = s.find_last_not_of(" \t\r");
    return s.substr(b, e - b + 1);
}

std::vector<std::string> read_lines(const std::string& path) {
    std::vector<std::string> lines;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) lines.push_back(line);
    return lines;
}

// Section name of a "[name]" line, empty otherwise.
std::string section_of(const std::string& line) {
    const std::string t = trim(line);
    return t.size() > 2 && t.front() == '[' && t.back() == ']' ? trim(t.substr(1, t.size() - 2)) : "";
}

std::vector<std::pair<std::string, std::string>> known_values(const Settings& s) {
    char zoom[32];
    std::snprintf(zoom, sizeof(zoom), "%g", s.display.zoom);
    return {{"window", to_string(s.display.mode)},
            {"width", std::to_string(s.display.width)},
            {"height", std::to_string(s.display.height)},
            {"renderer", s.display.renderer},
            {"vsync", s.display.vsync ? "1" : "0"},
            {"zoom", zoom},
            {"borders", s.display.blur_borders ? "blur" : "black"},
            {"skip_intro", s.skip_intro ? "1" : "0"}};
}

void apply(Settings& s, const std::string& key, const std::string& value) {
    DisplaySettings& d = s.display;
    char* end = nullptr;
    if (key == "skip_intro") {
        s.skip_intro = value != "0";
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

Settings load_settings(const std::string& path) {
    Settings s;
    std::string section;
    for (const std::string& line : read_lines(path)) {
        const std::string name = section_of(line);
        if (!name.empty()) {
            section = name;
            continue;
        }
        const auto eq = line.find('=');
        if (section != kSection || eq == std::string::npos) continue;
        apply(s, trim(line.substr(0, eq)), trim(line.substr(eq + 1)));
    }
    return s;
}

bool save_settings(const std::string& path, const Settings& settings) {
    auto values = known_values(settings);
    std::vector<bool> written(values.size(), false);
    std::ostringstream out;
    std::string section;
    bool seen = false;
    // the keys not yet written go to the end of our section
    auto flush = [&] {
        for (std::size_t i = 0; i < values.size(); ++i)
            if (!written[i]) out << values[i].first << " = " << values[i].second << "\n";
        written.assign(values.size(), true);
    };
    for (const std::string& line : read_lines(path)) {
        const std::string name = section_of(line);
        if (!name.empty()) {
            if (section == kSection) flush();
            section = name;
            seen = seen || name == kSection;
            out << line << "\n";
            continue;
        }
        const auto eq = line.find('=');
        if (section == kSection && eq != std::string::npos) {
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
    if (section == kSection) flush();
    if (!seen) {
        out << "[" << kSection << "]\n";
        flush();
    }
    std::ofstream file(path, std::ios::trunc);
    file << out.str();
    return static_cast<bool>(file);
}

}  // namespace funk
