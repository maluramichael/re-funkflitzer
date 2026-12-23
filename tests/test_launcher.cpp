// The logic of the launcher without a window (launcher/launcher_options.h): the command line for funkflitzer.exe, the
// checks of the fields, and the [launcher] section sharing funkflitzer.ini with the engine's own settings code.
#include <windows.h>

#include <shellapi.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "core/settings.h"
#include "launcher_options.h"
#include "re/test.h"

using re::test::check;
namespace launcher = funk::launcher;

namespace {

std::string temp_file(const char* name) {
    char dir[MAX_PATH] = {};
    GetTempPathA(MAX_PATH, dir);
    return std::string(dir) + name;
}

std::wstring widen(const std::string& s) {
    return std::wstring(s.begin(), s.end());  // ASCII paths of the temp folder
}

std::string narrow(const std::wstring& s) {  // the switches are ASCII
    std::string out;
    for (const wchar_t c : s) out += static_cast<char>(c);
    return out;
}

std::string slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// The command line the way the engine's wWinMain gets it: split by Windows, without the exe name.
std::vector<std::wstring> split(const std::wstring& line) {
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(line.c_str(), &argc);
    std::vector<std::wstring> out;
    for (int i = 1; argv && i < argc; ++i) out.push_back(argv[i]);
    if (argv) LocalFree(reinterpret_cast<HLOCAL>(argv));
    return out;
}

// Every switch the launcher can pass is one that app/main.cpp reads (FUNK_MAIN_CPP names that file).
std::string main_source() {
    return slurp(FUNK_MAIN_CPP);
}

// The switches the engine compares an argument with: every `== L"-name"` of the source.
std::set<std::string> switches_of(const std::string& source) {
    std::set<std::string> found;
    const std::string key = "== L\"-";
    for (std::size_t at = source.find(key); at != std::string::npos; at = source.find(key, at + key.size())) {
        const std::size_t begin = at + key.size() - 1, end = source.find('"', begin);
        if (end != std::string::npos) found.insert(source.substr(begin, end - begin));
    }
    return found;
}

// Switches the launcher has no box for, on purpose: they are not for the menus (-menu) or have another one.
const std::map<std::string, std::string> kNoControl = {
    {"-showcase-record", "the earlier name of -record"},
    {"-import-music", "no switch needed: the button on the Sound tab copies the music itself"},
    {"-race", "other mode: a race on a track in the window or headless"},
    {"-track", "other mode: with -race, the track"},
    {"-scene", "other mode: draw list over the backdrop"},
    {"-oracle", "other mode: compare with a dump of the original"},
    {"-view", "other mode: view centre of the track picture"},
    {"-menushot", "other mode: one menu page offscreen"},
    {"-out", "other mode: output of -menushot and the like"},
    {"-simdump", "other mode: simulation state as text"},
    {"-frames", "other mode: pictures of a race"},
    {"-resync", "other mode: replay of a recorded run"},
    {"-fncheck", "other mode: one function against recorded calls"},
    {"-fn", "other mode: with -fncheck"},
    {"-inject", "other mode: pickups for a trace"},
    {"-nocollect", "other mode: traces without pickups"},
    {"-aionly", "other mode: -race with computer drivers only"},
    {"-human", "other mode: -race with a human car; -autopilot is the box"},
    {"-count", "other mode: vehicles of a -race"},
    {"-free", "other mode: -resync runs freely"},
    {"-from", "other mode: -resync start step"},
    {"-steps", "other mode: length of a -race"},
    {"-every", "other mode: picture interval of -frames"},
    {"-tol", "other mode: tolerance of -resync"},
    {"-seconds", "test switch: ends a hidden run of the menus"},
};

// Switches that live in funkflitzer.ini, edited on Graphics, Sound and Game: the launcher writes the ini instead.
const std::set<std::string> kInIni = {"-renderer",     "-mode",         "-size",          "-zoom",
                                      "-borders",      "-sound-volume", "-engine-volume", "-announcer-volume",
                                      "-music-volume", "-skipintro",    "-original"};

// Switches of `source` that neither the launcher passes nor the ini holds nor kNoControl excuses.
std::vector<std::string> uncovered(const std::string& source, const std::vector<std::wstring>& passed) {
    std::set<std::string> known = kInIni;
    for (const std::wstring& a : passed) known.insert(narrow(a));
    std::vector<std::string> missing;
    for (const std::string& name : switches_of(source))
        if (!known.count(name) && !kNoControl.count(name)) missing.push_back(name);
    return missing;
}

}  // namespace

RE_TEST(launcher_builds_the_command_line_and_shares_the_ini) {
    // all switches at once, with values that need quotes: spaces, quotes, a trailing backslash
    launcher::Options all;
    all.game_dir = L"E:\\Games\\Funk Flitzer\\";
    all.save_dir = L"E:\\saves \"x\"";
    all.autopilot = true;
    all.seed = L"0xdc046e";
    all.record = L"out dir\\race.mp4";
    all.laps = L"3";
    all.cup = true;
    all.record_music = true;
    all.shot = L"menu.bmp";
    all.quit = true;
    all.background = true;
    check(launcher::validate(all).empty(), "all values are valid");
    const std::vector<std::wstring> args = launcher::engine_args(all);
    check(split(launcher::command_line(L"E:\\Program Files\\funkflitzer.exe", args)) == args,
          "the command line splits back into the same arguments");
    check(args.front() == L"-menu" && args.size() == 18, "-menu first, 18 arguments in all");
    const std::string source = main_source();
    check(!source.empty(), "app/main.cpp is readable");
    for (const std::wstring& a : args) {
        if (a.size() < 2 || a[0] != L'-') continue;
        const std::string name = narrow(a);
        check(source.find("L\"" + name + "\"") != std::string::npos, "main.cpp reads " + name);
    }

    // the other way round: a switch the engine learns without a box in the launcher makes this fail
    check(uncovered(source, args).empty(), "every switch of main.cpp has a box, an ini key or a reason");
    check(uncovered(source + " a == L\"-newswitch\"", args) == std::vector<std::string>{"-newswitch"},
          "a new switch is found missing");

    // video-only values stay out of a normal start, and the defaults pass nothing but -menu
    launcher::Options play = all;
    play.record.clear();
    const std::vector<std::wstring> without_video = launcher::engine_args(play);
    check(std::find(without_video.begin(), without_video.end(), L"-laps") == without_video.end() &&
              std::find(without_video.begin(), without_video.end(), L"-cup") == without_video.end(),
          "laps and cup only with a video");
    check(launcher::engine_args(launcher::Options{}) == std::vector<std::wstring>{L"-menu"}, "defaults: -menu only");

    // fields that cannot be passed
    launcher::Options bad;
    bad.laps = L"x3";
    check(!launcher::validate(bad).empty(), "laps: digits only");
    bad = {};
    bad.seed = L"123456789";
    check(!launcher::validate(bad).empty(), "seed: at most 8 hex digits");
    bad = {};
    bad.quit = true;
    check(!launcher::validate(bad).empty(), "-quit needs a screenshot");
    int w = 0, h = 0;
    float zoom = 0;
    check(launcher::parse_size(L"1280 x 720", w, h) && w == 1280 && h == 720, "size with blanks");
    check(!launcher::parse_size(L"100x100", w, h) && !launcher::parse_size(L"1920", w, h) &&
              !launcher::parse_size(L"1920x-1", w, h),
          "sizes the engine's ini would drop");
    check(launcher::parse_zoom(L"0.25", zoom) && zoom == 0.25f && !launcher::parse_zoom(L"9", zoom) &&
              !launcher::parse_zoom(L"1,5", zoom),
          "zoom from 0.25 to 8");

    // one file for both: the engine's settings and [launcher] keep each other's lines
    const std::string path = temp_file("funkflitzer_test_launcher.ini");
    DeleteFileA(path.c_str());
    funk::Settings settings;
    settings.display.width = 1600;
    settings.display.height = 900;
    settings.sound.music = 33;
    check(funk::save_settings(path, settings), "engine settings written");
    launcher::Options remembered;
    remembered.game_dir = L"E:\\Games\\Funk Flitzer";
    remembered.laps = L"2";
    remembered.cup = true;
    remembered.autopilot = true;  // once-only: must not be remembered
    remembered.record = L"never.mp4";
    check(launcher::save_options(widen(path), remembered), "launcher options written");
    settings.display.zoom = 2.0f;
    check(funk::save_settings(path, settings), "engine settings written again");
    const funk::Settings back = funk::load_settings(path);
    check(back.display.width == 1600 && back.display.zoom == 2.0f && back.sound.music == 33,
          "engine settings survive [launcher]");
    const launcher::Options loaded = launcher::load_options(widen(path));
    check(loaded.game_dir == remembered.game_dir && loaded.laps == L"2" && loaded.cup,
          "[launcher] survives the engine");
    check(!loaded.autopilot && loaded.record.empty() && slurp(path).find("never.mp4") == std::string::npos,
          "once-only values are not written");
    DeleteFileA(path.c_str());
}
