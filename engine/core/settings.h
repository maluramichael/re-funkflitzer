#pragma once
// funkflitzer.ini next to the exe. Order: command line before ini before default. Unattended runs (-shot, -quit,
// background mode) do not read it. Writing keeps every line it does not know.
#include <string>

namespace funk {

enum class WindowMode { Windowed, Borderless };

struct DisplaySettings {
    WindowMode mode = WindowMode::Windowed;
    int width = 1920;  // client area in windowed mode
    int height = 1080;
    std::string renderer = "auto";  // auto, d3d9, gdi
    bool vsync = true;
    float zoom = 1.0f;         // 1 = backdrop pixels 1:1; larger shows less of the track, bigger
    bool blur_borders = true;  // borders = blur|black: around the menus
};

struct Settings {
    DisplaySettings display;
    // "skip the intro films": the menus start without the publisher logo and the films. On by default; the films
    // are not part of the engine yet, so it makes no difference today.
    bool skip_intro = true;
};

// Missing file or keys keep the defaults; unreadable values too.
Settings load_settings(const std::string& path);
// Writes the known keys into their section and keeps all other lines. false on a write error.
bool save_settings(const std::string& path, const Settings& settings);

const char* to_string(WindowMode mode);
bool parse_window_mode(const std::string& text, WindowMode& mode);

}  // namespace funk
