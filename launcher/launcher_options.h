#pragma once
// What the launcher knows besides the settings of the engine (core/settings.h): the values that only the launcher
// keeps, and how they become the command line of funkflitzer.exe. No window code, so a test can run it.
//
// Where a value lives:
//   - Settings (window, size, renderer, vsync, zoom, borders, volumes, skip_intro): funkflitzer.ini, [display] and
//     [sound], read and written by the engine's own load_settings and save_settings. The launcher never passes them as
//     switches, the engine reads the ini on start.
//   - Options below: [launcher] of the same funkflitzer.ini. The engine keeps lines of sections it does not know, so
//     one file next to the exe holds everything and nothing has to be copied between two files.
//   - Once-only values (autopilot, video, screenshot, quit, background) are not remembered: a remembered -record
//     would turn every later start into a video render, a remembered -autopilot would take the wheel from the player.
#include <string>
#include <vector>

namespace funk::launcher {

struct Options {
    std::wstring game_dir;  // -game <dir>; empty: the folder of the exe (the engine's working directory)
    std::wstring save_dir;  // -save <dir>; empty: nothing is written
    // Developer, remembered. The three below only act together with a video file (-menu -record, app/main.cpp).
    std::wstring laps;          // -laps <n>; empty: the race length of the game's preferences
    bool cup = false;           // -cup: a whole cup instead of one race
    bool record_music = false;  // -record-music
    std::wstring seed;          // -seed <hex>; empty: not passed (a race seeds itself from the clock)
    // Developer, this start only.
    bool autopilot = false;   // -autopilot
    std::wstring record;      // -record <file.mp4>
    std::wstring shot;        // -shot <file.bmp>
    bool quit = false;        // -quit: with -shot, closes after the picture
    bool background = false;  // -background
};

// Empty when the values can be passed, else the reason, for the user.
std::wstring validate(const Options& options);

// The switches for funkflitzer.exe after the exe name, each switch and each value one element. Always starts with
// -menu. Assumes validate(options) is empty.
std::vector<std::wstring> engine_args(const Options& options);

// "exe" and the arguments as one command line, quoted so that CommandLineToArgvW gives back every element.
std::wstring command_line(const std::wstring& exe, const std::vector<std::wstring>& args);

// "1920x1080" to 1920 and 1080; false when it is no size the engine takes (320 to 16384 each, like the ini).
bool parse_size(const std::wstring& text, int& width, int& height);
std::wstring format_size(int width, int height);

// Zoom text to its value; false outside 0.25 to 8 (the engine's range).
bool parse_zoom(const std::wstring& text, float& zoom);
std::wstring format_zoom(float zoom);

// [launcher] of an ini file. Missing keys give the defaults; once-only values are neither read nor written.
Options load_options(const std::wstring& ini);
bool save_options(const std::wstring& ini, const Options& options);

}  // namespace funk::launcher
