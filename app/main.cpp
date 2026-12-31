// funkflitzer.exe: the own engine. Today it shows the race picture of a track at the window size.
//   funkflitzer [-game|-data <dir>] [-track <name>] [-size <w>x<h>] [-mode windowed|borderless] [-zoom <f>] [-borders
//   blur|black]
//               [-view <x>,<y>] [-renderer auto|d3d9|gdi] [-shot <file.bmp>] [-quit] [-background]
//               [-menu [-skipintro] [-original] [-save <dir>] [-seconds <n>]]
//               [-scene <draw list>] [-oracle <dir>]
// -menu runs the menus and the flow to a race and its results (see ui/menu_flow.h) instead of the track.
// -seconds ends the menus after that time (for tests).
// -game (or -data) is the installed game (with the Data folder), default the folder of the program, else the current
// folder, else the one the launcher keeps (core/folders.h).
// -scene draws the calls of a draw list (gfx/race_scene.h) over the backdrop, the view centred where the list was
// taken. -oracle <dir> compares instead: it renders the list at the size and scroll it was taken at and compares
// palette indices and depth with screen.bin and depth.bin in <dir>, writes engine.bmp, oracle.bmp, diff.bmp and
// compare.txt there and ends.
// Settings: command line before funkflitzer.ini (core/folders.h: data_folder) before default. -shot, -quit and
// background mode do not read the ini.
#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "audio/sound_system.h"
#include "core/background.h"
#include "core/elapsed.h"
#include "core/folders.h"
#include "core/settings.h"
#include "data/controls.h"
#include "flow_record.h"
#include "gfx/camera.h"
#include "gfx/model_draw.h"
#include "gfx/race_scene.h"
#include "gfx/view.h"
#include "platform/cd_drive.h"
#include "platform/joystick.h"
#include "platform/presenter.h"
#include "platform/window.h"
#include "race_loop.h"
#include "re/log.h"
#include "re/video_recorder.h"
#include "re/win32/audio_output.h"
#include "record_sound.h"
#include "sim/driver_input.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
#include "sim/resync.h"
#include "sim/sim_dump.h"
#include "start_log.h"
#include "ui/menu_screen.h"
#include "ui/performance.h"
#include "ui/shot.h"
#include "video_race_picture.h"
#include "window_race.h"
#include "world/track.h"

namespace {

struct Options {
    std::string game;  // "": core/folders.h finds it
    std::string track = "frogpond";
    std::string shot;
    std::string scene;
    std::string oracle;
    bool menu = false;         // -menu: the menus of the original in the window, up to a race and its results
    bool cup = false;          // -menu -record <mp4> -cup: the video plays a whole cup instead of one race
    bool skipintro = false;    // -skipintro: no intro films (the setting is on by default)
    bool original = false;     // -original: original mode, nothing the engine adds
    bool cheats = false;       // -cheats: the teleporter in the F10 menu, as [display] cheats
    std::string save;          // -save <dir>: where new players are written
    std::string menushot;      // -menushot <screen> -out <bmp>: a menu screen offscreen
    std::string import_music;  // -import-music <file.cue|cd>: the music of the game CD into <game>/music
    // the simulation: -race <track> -aionly; with -simdump, -frames or -resync it runs without a window
    bool race = false;
    bool aionly = false;
    std::string simdump, frames, resync, out, fncheck, fn, inject;
    int steps = 1500;
    double seconds = 0;         // -seconds <n> with -menu: end after that time (for tests), 0: until closed
    std::string record;         // -record <file.mp4>: the race offscreen in 1920x1080 into a video
    bool record_music = false;  // -record-music: the music files in that video (off: the videos get published)
    int laps = 0;               // -laps <n>: laps of the race, 0 = raceLength of the game ini
    unsigned from = 0;          // -from <step> with -resync: the first step compared
    bool human = false;         // -human: vehicle 0 is a human driver (keys of control1.ini)
    bool autopilot = false;     // -autopilot: the same car, driven by the computer driver
    bool free_run = false;      // -free with -resync: load the first state only, then run freely
    bool no_collect = false;    // -nocollect: no vehicle picks up a box (the first traces of the original were made so)
    int count = 1;              // -count <n>: vehicles in the race, 1 to 4 (the original's -count:)
    int every = 10;
    double tolerance = 1e-3;          // -resync: floats differ when they are further apart than this
    std::uint32_t seed = 0x00dc046e;  // g_random at the start of race state 5 in the traces
    bool seed_given = false;          // -seed; else -resync takes the seed of the trace
    int view_x = -1;                  // -1: middle of the backdrop
    int view_y = -1;
    bool quit = false;
    // values given on the command line, they win over the ini
    std::string renderer, mode, size, zoom, borders;
    std::string sound_volume, engine_volume, announcer_volume, music_volume;  // 0 to 100
};

// To the code page of the process: UTF-8 from Windows 10 1903 on (utf8.manifest).
std::string narrow(const wchar_t* s) {
    const int n = WideCharToMultiByte(CP_ACP, 0, s, -1, nullptr, 0, nullptr, nullptr);
    std::string out(n > 0 ? static_cast<std::size_t>(n - 1) : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_ACP, 0, s, -1, &out[0], n, nullptr, nullptr);
    return out;
}

bool parse(int argc, wchar_t** argv, Options& o, std::string& error) {
    for (int i = 1; i < argc; ++i) {
        const std::wstring a = argv[i];
        if (a == L"-quit") {
            o.quit = true;
            continue;
        }
        if (a == L"-menu") {
            o.menu = true;
            continue;
        }
        if (a == L"-skipintro") {
            o.skipintro = true;
            continue;
        }
        if (a == L"-cheats") {
            o.cheats = true;
            continue;
        }
        if (a == L"-original") {
            o.original = true;
            continue;
        }
        if (a == L"-background") {
            _wputenv_s(L"FUNKFLITZER_BACKGROUND", L"1");  // children inherit it
            continue;
        }
        if ((a == L"-showcase-record" || a == L"-record") && i + 1 < argc) {  // -record: the earlier name
            o.record = narrow(argv[++i]);
            continue;
        }
        if (a == L"-laps" && i + 1 < argc) {
            o.laps = std::max(0, static_cast<int>(std::wcstol(argv[++i], nullptr, 10)));
            continue;
        }
        if (a == L"-autopilot") {
            o.human = true;
            o.autopilot = true;
            continue;
        }
        if (a == L"-cup") {
            o.cup = true;
            continue;
        }
        if (a == L"-record-music") {
            o.record_music = true;
            continue;
        }
        if (a == L"-human") {
            o.human = true;
            continue;
        }
        if (a == L"-free") {
            o.free_run = true;
            continue;
        }
        if (a == L"-inject" && i + 1 < argc) {
            o.inject = narrow(argv[++i]);
            continue;
        }
        if (a == L"-nocollect") {
            o.no_collect = true;
            continue;
        }
        if (a == L"-aionly") {
            o.aionly = true;
            continue;
        }
        if (a == L"-race" && i + 1 < argc) {
            o.race = true;
            o.track = narrow(argv[++i]);
            continue;
        }
        if (a == L"-from" && i + 1 < argc) {
            o.from = static_cast<unsigned>(std::wcstoul(argv[++i], nullptr, 10));
            continue;
        }
        if (a == L"-count" && i + 1 < argc) {
            o.count = std::wcstol(argv[++i], nullptr, 10);
            continue;
        }
        if ((a == L"-steps" || a == L"-every") && i + 1 < argc) {
            const int value = std::wcstol(argv[++i], nullptr, 10);
            if (value <= 0) {
                error = narrow(a.c_str()) + " wants a number above 0";
                return false;
            }
            (a == L"-steps" ? o.steps : o.every) = value;
            continue;
        }
        if (a == L"-seconds" && i + 1 < argc) {
            o.seconds = std::wcstod(argv[++i], nullptr);
            continue;
        }
        if (a == L"-tol" && i + 1 < argc) {
            o.tolerance = std::wcstod(argv[++i], nullptr);
            continue;
        }
        if (a == L"-seed" && i + 1 < argc) {
            o.seed = static_cast<std::uint32_t>(std::wcstoul(argv[++i], nullptr, 16));
            o.seed_given = true;
            continue;
        }
        std::string* target = a == L"-game"               ? &o.game
                              : a == L"-data"             ? &o.game
                              : a == L"-track"            ? &o.track
                              : a == L"-simdump"          ? &o.simdump
                              : a == L"-frames"           ? &o.frames
                              : a == L"-resync"           ? &o.resync
                              : a == L"-fncheck"          ? &o.fncheck
                              : a == L"-fn"               ? &o.fn
                              : a == L"-out"              ? &o.out
                              : a == L"-shot"             ? &o.shot
                              : a == L"-renderer"         ? &o.renderer
                              : a == L"-mode"             ? &o.mode
                              : a == L"-size"             ? &o.size
                              : a == L"-zoom"             ? &o.zoom
                              : a == L"-borders"          ? &o.borders
                              : a == L"-sound-volume"     ? &o.sound_volume
                              : a == L"-engine-volume"    ? &o.engine_volume
                              : a == L"-announcer-volume" ? &o.announcer_volume
                              : a == L"-music-volume"     ? &o.music_volume
                              : a == L"-scene"            ? &o.scene
                              : a == L"-oracle"           ? &o.oracle
                              : a == L"-menushot"         ? &o.menushot
                              : a == L"-save"             ? &o.save
                              : a == L"-import-music"     ? &o.import_music
                                                          : nullptr;
        if (a == L"-view" && i + 1 < argc) {
            if (std::swscanf(argv[++i], L"%d,%d", &o.view_x, &o.view_y) != 2) {
                error = "-view wants <x>,<y>";
                return false;
            }
        } else if (target && i + 1 < argc) {
            *target = narrow(argv[++i]);
        } else {
            error = "missing value or unknown switch: " + narrow(argv[i]);
            return false;
        }
    }
    return true;
}

// One volume of the command line over the setting; false with a reason when it is no number from 0 to 100.
bool apply_volume(const std::string& text, const char* name, int& value, std::string& error) {
    if (text.empty()) return true;
    char* end = nullptr;
    const long v = std::strtol(text.c_str(), &end, 10);
    if (*end != '\0' || text.empty() || v < 0 || v > 100) {
        error = std::string(name) + " wants a number from 0 to 100";
        return false;
    }
    value = static_cast<int>(v);
    return true;
}

bool apply(const Options& o, funk::SoundSettings& s, std::string& error) {
    return apply_volume(o.sound_volume, "-sound-volume", s.sound, error) &&
           apply_volume(o.engine_volume, "-engine-volume", s.engine, error) &&
           apply_volume(o.announcer_volume, "-announcer-volume", s.announcer, error) &&
           apply_volume(o.music_volume, "-music-volume", s.music, error);
}

// Command line values over the settings; false with a reason for a bad value.
bool apply(const Options& o, funk::DisplaySettings& d, std::string& error) {
    if (!o.renderer.empty()) d.renderer = o.renderer;
    if (!o.mode.empty() && !funk::parse_window_mode(o.mode, d.mode)) {
        error = "-mode wants windowed or borderless";
        return false;
    }
    if (!o.size.empty() &&
        (std::sscanf(o.size.c_str(), "%dx%d", &d.width, &d.height) != 2 || d.width <= 0 || d.height <= 0)) {
        error = "-size wants <w>x<h>";
        return false;
    }
    if (!o.borders.empty()) {
        if (o.borders != "blur" && o.borders != "black") {
            error = "-borders wants blur or black";
            return false;
        }
        d.blur_borders = o.borders == "blur";
    }
    if (!o.zoom.empty()) {
        char* end = nullptr;
        d.zoom = std::strtof(o.zoom.c_str(), &end);
        if (*end != '\0' || d.zoom < 0.25f || d.zoom > 8.0f) {
            error = "-zoom wants a number from 0.25 to 8";
            return false;
        }
    }
    return true;
}

std::string exe_dir() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const std::string path = narrow(exe);
    return path.substr(0, path.find_last_of("\\/") + 1);
}

// data_folder() for the program: its paths in the code page the engine opens files with, the log in UTF-8 as anvil
// takes it. Both are the same from Windows 10 1903 on.
const funk::DataFolder& data() {
    static const funk::DataFolder kData = [] {
        wchar_t exe[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        const std::wstring path = exe;
        funk::DataFolder out =
            funk::data_folder(funk::utf8_from_wide(path.substr(0, path.find_last_of(L"\\/")).c_str()));
        out.dir = funk::ansi_from_utf8(out.dir);
        out.ini = funk::ansi_from_utf8(out.ini);
        return out;
    }();
    return kData;
}

// Without this, Windows scales the window on a desktop with more than 100 % and the image is no longer 1:1.
void dpi_aware() {
    using Fn = BOOL(WINAPI*)();
    const auto fn = reinterpret_cast<Fn>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDPIAware"));
    if (fn) fn();  // not on XP
}

int fail(const std::string& message) {
    re::log_line("error: %s", message.c_str());
    if (!funk::background_mode()) MessageBoxA(nullptr, message.c_str(), "Funk-Flitzer", MB_ICONERROR);
    return 1;
}

funk::Image to_image(const std::vector<std::uint8_t>& pixels, int w, int h, const funk::Palette& palette) {
    funk::Image image(w, h);
    for (std::size_t i = 0; i < image.pixels.size(); ++i) image.pixels[i] = palette[pixels[i]] | 0xFF000000u;
    return image;
}

std::vector<std::uint8_t> read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

// -oracle: the list rendered where it was taken, compared with the screen and depth of the original.
int compare_with_oracle(const funk::RaceScene& scene, funk::Assets& assets, const funk::DrawList& list,
                        const funk::Palette& palette, const std::string& dir) {
    const int w = list.width, h = list.height;
    const std::vector<std::uint8_t> screen = read_file(dir + "/screen.bin");
    const std::vector<std::uint8_t> depth = read_file(dir + "/depth.bin");
    if (w <= 0 || h <= 0 || screen.size() < static_cast<std::size_t>(w) * h || depth.size() < 2u * w * h) {
        return fail("oracle: screen.bin or depth.bin missing or too short in " + dir);
    }
    const std::size_t depth_pitch = depth.size() / static_cast<std::size_t>(h);  // bytes per row
    const funk::Surface s =
        funk::render_race_view(scene, assets, list, w, h, list.scroll_x, list.scroll_y, list.stipple_phase);
    funk::Image diff(w, h);
    std::size_t same_pixels = 0, same_depth = 0;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const std::size_t at = static_cast<std::size_t>(y) * w + x;
            const std::size_t d = static_cast<std::size_t>(y) * depth_pitch + 2u * x;
            const int oracle_depth = depth[d] | depth[d + 1] << 8;
            const bool pixel_ok = s.pixels[at] == screen[at];
            same_pixels += pixel_ok;
            same_depth += s.depth[at] == oracle_depth;
            const std::uint32_t c = palette[screen[at]];
            const std::uint32_t grey = (((c >> 16 & 0xff) + (c >> 8 & 0xff) + (c & 0xff)) / 6) * 0x010101u;
            diff.pixels[at] = 0xFF000000u | (pixel_ok ? grey : 0xff0000u);
        }
    }
    const double n = static_cast<double>(w) * h;
    char text[256];
    std::snprintf(text, sizeof text, "pixels %zu of %.0f equal (%.3f %%), depth %zu equal (%.3f %%), %zu draw calls\n",
                  same_pixels, n, 100.0 * same_pixels / n, same_depth, 100.0 * same_depth / n, list.calls.size());
    re::log_line("oracle %s: %s", dir.c_str(), text);
    std::ofstream(dir + "/compare.txt") << text;
    funk::save_bmp(to_image(s.pixels, w, h, palette), dir + "/engine.bmp");
    funk::save_bmp(to_image(screen, w, h, palette), dir + "/oracle.bmp");
    funk::save_bmp(diff, dir + "/diff.bmp");
    if (!assets.error().empty()) re::log_line("assets: %s", assets.error().c_str());
    return 0;
}

funk::sim::SimOptions sim_options(const Options& o) {
    funk::sim::SimOptions options;
    options.game_dir = o.game;
    options.track = o.track;
    options.seed = o.seed;
    options.vehicle_count = o.count;
    options.human = o.human;
    options.autopilot = o.autopilot;
    options.laps = o.laps;
    return options;
}

// the random state of the first record: the start code of the script draws from the state before it
std::uint32_t trace_seed(const std::string& path, std::uint32_t seed) {
    std::ifstream trace(path);
    std::string word;
    while (trace >> word && word != "random") {
    }
    if (trace >> word) return static_cast<std::uint32_t>(std::stoul(word, nullptr, 16));
    return seed;
}

// -fncheck or -resync: its name, what it counts and the trace it read
struct TraceCheck {
    const char* what = "";
    const char* unit = "";
    std::string input;
};

// the report into -out, else <what>.txt next to the program; 0 when nothing differs
int save_report(const Options& o, const TraceCheck& check, const std::string& report,
                const funk::sim::ResyncResult& result) {
    const std::string path = o.out.empty() ? exe_dir() + check.what + ".txt" : o.out;
    std::ofstream(path) << report;
    re::log_line("%s %s: %zu %s compared, %zu differ, report in %s", check.what, check.input.c_str(), result.steps,
                 check.unit, result.differing, path.c_str());
    return result.differing == 0 ? 0 : 1;
}

// -inject <step>:<vehicle>:<type>,...: the vehicle holds that pickup from this step on (for pictures of the weapons)
struct Injection {
    int step = 0;
    unsigned vehicle = 0;
    int type = 0;
};

std::vector<Injection> parse_injections(const std::string& text) {
    std::vector<Injection> injections;
    std::istringstream list(text);
    std::string item;
    while (std::getline(list, item, ',')) {
        Injection in;
        if (std::sscanf(item.c_str(), "%d:%u:%d", &in.step, &in.vehicle, &in.type) == 3) injections.push_back(in);
    }
    return injections;
}

void log_race_end(const Options& o, const funk::sim::RaceSim& sim) {
    re::log_line("race %s: %d steps, %zu vehicles", o.track.c_str(), o.steps, sim.vehicles.size());
    for (const funk::sim::Vehicle& v : sim.vehicles) {
        re::log_line("  vehicle %d: lap %u waypoint %d at %.2f %.2f", v.index, v.lap, v.waypoint, v.position.x,
                     v.position.y);
    }
}

// -race with -simdump, -frames or -resync: the simulation without a window, as fast as it goes.
int run_race_headless(const Options& o) {
    funk::sim::SimOptions options = sim_options(o);
    if (!o.resync.empty() && !o.seed_given) options.seed = trace_seed(o.resync, options.seed);
    options.collect_pickups = !o.no_collect;
    funk::sim::RaceSim sim;
    std::string error;
    if (!sim.load(options, error)) return fail(error);

    if (!o.fncheck.empty()) {
        std::ifstream in(o.fncheck);
        if (!in) return fail("cannot open " + o.fncheck);
        std::ostringstream report;
        const funk::sim::ResyncResult result = funk::sim::run_fncheck(sim, in, o.fn, report, o.tolerance);
        return save_report(o, {"fncheck", "calls", o.fncheck}, report.str(), result);
    }

    if (!o.resync.empty()) {
        std::ifstream in(o.resync);
        if (!in) return fail("cannot open " + o.resync);
        std::ostringstream report;
        const funk::sim::ResyncResult result =
            funk::sim::run_resync(sim, in, report, o.tolerance, o.free_run, o.from, o.inject);
        return save_report(o, {"resync", "steps", o.resync}, report.str(), result);
    }

    std::ofstream dump;
    if (!o.simdump.empty()) {
        dump.open(o.simdump, std::ios::binary);
        if (!dump) return fail("cannot write " + o.simdump);
    }
    funk::Track track;
    std::unique_ptr<funk::sim::RacePicture> picture;
    if (!o.frames.empty()) {
        if (!funk::load_track(o.game + "/Data", o.track, track, error)) return fail(error);
        CreateDirectoryA(o.frames.c_str(), nullptr);
        picture = std::make_unique<funk::sim::RacePicture>(sim, track, o.game + "/Data");
        picture->settle();
    }
    const std::vector<Injection> injections = parse_injections(o.inject);
    for (int step = 0; step < o.steps; ++step) {
        for (const Injection& in : injections) {
            if (in.step == step && in.vehicle < sim.vehicles.size()) sim.vehicles[in.vehicle].pickup.fill(in.type);
        }
        if (dump.is_open()) funk::sim::write_record(dump, sim, false);
        if (picture) {
            picture->follow();
            if (step % o.every == 0) {
                const funk::Surface s = picture->render();
                char name[32];
                std::snprintf(name, sizeof name, "/step_%05d.bmp", step);
                if (!funk::save_bmp(to_image(s.pixels, s.width, s.height, track.palette), o.frames + name)) {
                    return fail("cannot write " + o.frames + name);
                }
            }
        }
        sim.step();
    }
    if (dump.is_open()) funk::sim::write_record(dump, sim, false);
    log_race_end(o, sim);
    return 0;
}

// -race with -record: the race drawn offscreen as a 1920x1080 window shows it, into an MP4 with the anvil recorder.
// The logic runs 62.5 steps a second; the pacer takes a picture for 60 of them, so the video plays in real time. Ends
// 5 seconds after the race is over.
int run_race_record(const Options& o) {
    constexpr int kWidth = 1920;
    constexpr int kHeight = 1080;
    std::string error;
    funk::Track track;
    if (!funk::load_track(o.game + "/Data", o.track, track, error)) return fail(error);
    funk::sim::RaceSim sim;
    if (!sim.load(sim_options(o), error)) return fail(error);
    const funk::RaceView view = funk::race_view(kWidth, kHeight, track.backdrop.width, track.backdrop.height, 1.0f);
    funk::sim::RacePicture picture(sim, track, o.game + "/Data", view.width, view.height);
    picture.settle();

    funk::HudFonts hud;
    if (!hud.load(o.game + "/Data", error)) return fail(error);

    re::VideoFormat format;
    format.width = kWidth;
    format.height = kHeight;
    format.fps = 60;
    format.audio_rate = funk::audio::kMixRate;
    // the effects of the race into the video
    funk::audio::SoundSystem sound(o.game, funk::recording_volumes(o.record_music));
    sim.sound.enabled = true;
    sim.sound.loudness = [&picture](float x, float y, float z) { return picture.loudness(funk::Vec3{x, y, z}); };
    sim.sound.announcer_done = [&sound] { return sound.announcer_done(); };
    sound.begin_race(o.track, sim.game_ini.get_int(sim.track_name, "MusicID", 0));
    sound.start_race_music();
    re::VideoRecorder recorder;
    if (!recorder.open(o.record, format)) return fail(recorder.error());
    re::VideoPacer pacer(62.5 / 60.0);

    int tail = 0;
    const int limit = o.steps > 1500 ? o.steps : 60 * 63 * 20;  // -steps, at least 20 minutes of race
    for (int step = 0; step < limit && tail < 5 * 63; step++) {
        if (sim.is_over()) {
            tail++;
        } else {
            sim.step();
            sound.apply(sim.sound.take());
        }
        picture.follow();
        if (!pacer.step()) continue;
        const funk::Image image = funk::enlarge_view(funk::video_race_picture(picture, sim, track.palette, hud, true),
                                                     view, track.palette, kWidth, kHeight);
        const std::vector<std::int16_t> pairs = funk::sound_of_picture(recorder, sound);
        if (!recorder.frame(image.pixels.data(), image.pixels.size() * 4, pairs.data())) return fail(recorder.error());
    }
    if (!recorder.finish()) return fail(recorder.error());
    re::log_line("record %s: %lld pictures, race %s", o.record.c_str(), recorder.frames(),
                 sim.is_over() ? "over" : "not over");
    for (const funk::sim::Vehicle& v : sim.vehicles) {
        re::log_line("  vehicle %d: place %d time %d laps %u", v.index, v.view_rank, v.view_time, v.view_laps);
    }
    return sim.is_over() ? 0 : 1;
}
// -import-music <file.cue|cd>: the music of the game CD into <game>/music
int import_music(const Options& o) {
    std::string from = o.import_music;
    funk::audio::CdImport done;
    if (from == "cd") {
        const funk::CdDriveImport drive = funk::import_cd_drive(o.game);
        if (drive.drive) from = std::string("drive ") + drive.drive + ":";
        done = drive;
    } else {
        done = funk::audio::import_cue(from, o.game);
    }
    re::log_line("music from %s: %d tracks copied, %d already there", from.c_str(), done.written, done.kept);
    return done.error.empty() ? 0 : fail("music: " + done.error);
}

funk::FlowRecordOptions flow_record_options(const Options& o) {
    funk::FlowRecordOptions record;
    record.game_dir = o.game;
    record.save_dir = o.save;
    record.out = o.record;
    record.seed = o.seed;
    record.laps = o.laps;
    record.music = o.record_music;
    record.cup = o.cup;
    return record;
}

// What the window shows without the menus: a picture of the track and the point of it in the middle of the window.
struct TrackPicture {
    funk::IndexedImage image;
    int cx = 0;
    int cy = 0;
};

// -scene: the calls of a draw list over the whole backdrop, centred where the list was taken. Returns the exit code
// when the program ends here: the list cannot be read, or -oracle compares it instead.
std::optional<int> draw_scene(const Options& o, const funk::Track& track, TrackPicture& shown) {
    std::string error;
    std::ifstream in(o.scene);
    funk::DrawList list;
    if (!in || !funk::parse_draw_list(in, list, error)) return fail(o.scene + ": " + (in ? error : "cannot open"));
    funk::Camera camera;
    camera.set_model(track.model, track.backdrop.width, track.backdrop.height);
    funk::Assets assets(o.game + "/Data");
    const funk::RaceScene scene{track.backdrop, track.depth, camera, funk::find_color(track.palette, 0, 0, 0)};
    if (!o.oracle.empty()) return compare_with_oracle(scene, assets, list, track.palette, o.oracle);
    // drawn over the whole backdrop once; the stipple keeps the pattern it had in the view of the list
    const int phase = (list.stipple_phase + list.scroll_x + list.scroll_y) & 1;
    shown.image.pixels =
        funk::render_race_view(scene, assets, list, track.backdrop.width, track.backdrop.height, 0, 0, phase).pixels;
    if (!assets.error().empty()) re::log_line("assets: %s", assets.error().c_str());
    shown.cx = list.scroll_x + list.width / 2;
    shown.cy = list.scroll_y + list.height / 2;
    return std::nullopt;
}

// -race in the window without the menus; the original runs a logic step every 16 ms
struct WindowRace {
    funk::sim::RaceSim sim;
    std::unique_ptr<funk::sim::RacePicture> picture;
    DWORD last_tick = 0;
    DWORD owed = 0;
    bool over = false;
    float zoom = 1.0f;  // of the settings
    float scale = 1.0f;
};

// Vehicle::OnInput once per frame (message 0x1001), then the steps the clock owes (0x1002)
void advance_race(WindowRace& race, funk::Window& window, const funk::ControlBindings& bindings) {
    const DWORD now = GetTickCount();
    race.owed += funk::elapsed_ms(now, race.last_tick);
    race.last_tick = now;
    if (race.owed > 160) race.owed = 160;
    funk::sim::RaceSim& sim = race.sim;
    if (!sim.vehicles.empty() && sim.vehicles[0].is_human() && sim.vehicles[0].control != 2) {
        funk::sim::DeviceInput devices;
        devices.key_down = [&window](int key) { return window.key_down(key); };
        sim.vehicles[0].on_input(funk::sim::driver_keys(devices, &bindings));
    }
    while (race.owed >= 16 && !race.over) {
        sim.step();
        race.picture->follow();
        race.owed -= 16;
        if (sim.is_over()) {
            race.over = true;
            for (const funk::sim::Vehicle& v : sim.vehicles) {
                re::log_line("race over: vehicle %d place %d time %d laps %u", v.index, v.view_rank, v.view_time,
                             v.view_laps);
            }
        }
    }
}

// the view follows the window like the race of the menus
void show_race(WindowRace& race, funk::Window& window, const funk::Track& track, TrackPicture& shown) {
    funk::sim::RacePicture& picture = *race.picture;
    const int cw = window.width(), ch = window.height();
    if (cw > 0 && ch > 0) {
        const funk::RaceView view = funk::race_view(cw, ch, track.backdrop.width, track.backdrop.height, race.zoom);
        if (view.width != picture.view_width || view.height != picture.view_height) {
            picture.view_width = shown.image.width = view.width;
            picture.view_height = shown.image.height = view.height;
            picture.settle();
            shown.cx = view.width / 2;
            shown.cy = view.height / 2;
        }
        race.scale = view.scale;
    }
    shown.image.pixels = picture.render().pixels;
}

// Without -menu: the backdrop of the track in the window, with the calls of -scene or the race of -race on it.
int run_track_window(const Options& o) {
    std::string error;
    const bool unattended = !o.shot.empty() || o.quit || funk::background_mode();
    const std::string& ini = data().ini;
    funk::Settings settings = unattended ? funk::Settings{} : funk::load_settings(ini);
    if (!apply(o, settings.display, error)) return fail(error);
    const funk::DisplaySettings& d = settings.display;

    funk::Track track;
    if (!funk::load_track(o.game + "/Data", o.track, track, error)) return fail(error);
    TrackPicture shown{track.backdrop, track.backdrop.width / 2, track.backdrop.height / 2};
    if (!o.scene.empty()) {
        if (const std::optional<int> code = draw_scene(o, track, shown)) return *code;
    }
    WindowRace race;
    if (o.race) {
        if (!race.sim.load(sim_options(o), error)) return fail(error);
        race.picture = std::make_unique<funk::sim::RacePicture>(race.sim, track, o.game + "/Data");
        race.picture->settle();
        race.zoom = d.zoom;
        shown.image.width = race.picture->view_width;
        shown.image.height = race.picture->view_height;
        shown.image.pixels.assign(static_cast<std::size_t>(shown.image.width) * shown.image.height, 0);
        shown.cx = shown.image.width / 2;
        shown.cy = shown.image.height / 2;
    }
    if (o.view_x >= 0) shown.cx = o.view_x;
    if (o.view_y >= 0) shown.cy = o.view_y;
    re::log_line("track %s: backdrop %dx%d, centre %d,%d", o.track.c_str(), track.backdrop.width, track.backdrop.height,
                 shown.cx, shown.cy);

    try {
        funk::Window window("Funk-Flitzer", d.width, d.height, d.mode);
        std::unique_ptr<funk::Presenter> presenter = funk::make_presenter(d.renderer, window.handle(), d.vsync);
        re::log_line("renderer: %s, %s", presenter->name().c_str(), funk::to_string(window.mode()));
        bool shot_done = o.shot.empty();
        race.last_tick = GetTickCount();
        const funk::KeyBindings keys = funk::load_key_bindings_file(o.game + "/control1.ini");
        funk::ControlBindings bindings;  // the keyboard only, whatever device the file has
        funk::set_keys(bindings, keys);
        if (o.human && !o.autopilot) {
            re::log_line("control1.ini: %zu keys for Accelerate, Brake, TurnLeft, TurnRight, Fire",
                         keys.accelerate.size() + keys.brake.size() + keys.turn_left.size() + keys.turn_right.size() +
                             keys.fire.size());
        }
        while (window.pump_messages()) {
            window.take_input();  // not used here, but it must not pile up
            if (race.picture) {
                advance_race(race, window, bindings);
                show_race(race, window, track, shown);
            }
            if (window.take_mode_changed() && !unattended) {
                settings.display.mode = window.mode();
                funk::save_settings(ini, settings);
            }
            const int w = window.width(), h = window.height();
            bool drawn = false;
            if (w > 0 && h > 0) {
                const float zoom =
                    race.picture ? race.scale : funk::fill_zoom(w, h, shown.image.width, shown.image.height, d.zoom);
                drawn = presenter->draw_view(shown.image, track.palette, w, h, shown.cx, shown.cy, zoom);
            }
            if (drawn && !shot_done) {
                funk::Image back;
                if (!presenter->read_back(back) || !funk::save_bmp(back, o.shot)) return fail("shot failed: " + o.shot);
                re::log_line("shot %s (%dx%d)", o.shot.c_str(), back.width, back.height);
                shot_done = true;
            }
            // with a human car (keys or autopilot) -quit waits for the end of the race
            if (o.quit && shot_done && (!o.human || race.over)) break;
            Sleep(drawn ? 1 : 15);
        }
    } catch (const std::exception& e) {
        return fail(e.what());
    }
    return 0;
}
// -original, -skipintro and -cheats over the settings
void apply_switches(const Options& o, funk::Settings& settings) {
    if (o.original) settings.original = true;
    if (settings.original) settings.skip_intro = false;  // the films play as in the original; -skipintro still skips
    if (o.skipintro) settings.skip_intro = true;
    if (o.cheats) settings.cheats = true;
}

// the game pad and the stick as arrow keys in the menus
void add_pad_keys(funk::Win32Pads& pad, funk::Window& window, funk::ui::MenuScreen& screen, funk::WindowInput& input) {
    const std::vector<int> keys = pad.menu_keys(window.handle());
    // the same device may be what a field of the controls page waits for
    if (screen.flow().current().wants_joystick()) return;
    for (const int vk : keys) input.keys.push_back({vk, 0, false, false});
}

// where the controls of a new page are in the window, for drivers that click like a player
void log_page_controls(funk::ui::MenuScreen& screen) {
    std::string line = "menu page " + screen.flow().page() + ":";
    for (const auto& c : screen.flow().current().page().controls()) {
        int x = 0, y = 0;
        screen.to_window(c->x + c->width / 2, c->y + c->height / 2, x, y);
        char item[40];
        std::snprintf(item, sizeof item, " %x@%d,%d", c->id, x, y);
        line += item;
    }
    re::log_line("%s", line.c_str());
}
}  // namespace

// The menus of the original in the window (-menu): from the main menu over name, track and car to a race (the stand-in
// race until the simulation is connected) and its results. Mouse and keyboard as in the original.
int run_menu(const Options& o) {
    std::string error;
    const bool unattended = !o.shot.empty() || o.quit || funk::background_mode();
    const std::string& ini = data().ini;
    funk::Settings settings = unattended ? funk::Settings{} : funk::load_settings(ini);
    if (!apply(o, settings.display, error) || !apply(o, settings.sound, error)) return fail(error);
    apply_switches(o, settings);
    try {
        const funk::DisplaySettings& d = settings.display;
        funk::Window window("Funk-Flitzer", d.width, d.height, d.mode);
        funk::Performance performance(unattended, o.autopilot);  // before the presenter that draws it
        performance.apply(d);
        performance.store = [&](re::perf::Level level) {
            settings.display.performance = level;
            if (!unattended) funk::save_settings(ini, settings);
        };
        std::unique_ptr<funk::Presenter> presenter = funk::make_presenter(d.renderer, window.handle(), d.vsync);
        presenter->set_overlay(&performance.display);
        // Sound only for a person at the machine: -shot and -quit runs have none, background mode mixes it without a
        // device. The output is declared after the sound system, so that it stops pulling before that goes.
        std::unique_ptr<funk::audio::SoundSystem> sound;
        std::optional<re::win32::AudioOutput> output;
        if (!unattended || funk::background_mode()) {
            sound = std::make_unique<funk::audio::SoundSystem>(o.game, volumes_of(settings.sound));
            output.emplace(
                funk::audio::kMixRate, [&sound](std::int16_t* out, std::size_t frames) { sound->mix(out, frames); },
                re::AudioOutputOptions{"FUNKFLITZER_BACKGROUND"});
        }
        funk::Win32Pads pad;  // in the menus too: the pad and the stick are the arrows, A Return, B Escape
        // the races of the menus run on the simulation in this window
        funk::WindowRaceRunner runner(window, *presenter, o.game, d.zoom, o.autopilot);
        runner.sound = sound.get();
        runner.performance = &performance;
        runner.original = settings.original;
        if (!settings.original) runner.pad = &pad;
        if (o.seed_given) runner.seed = o.seed;
        // players, settings of the option pages and bound keys: -save, else save/ of the data folder; never the game
        // folder. Unattended runs write nothing unless -save asks for it.
        const std::string save = !o.save.empty() || unattended ? o.save : data().dir + "\\save";
        re::log_line("step: opening the game data");
        funk::ui::MenuScreen screen(o.game, save, &runner, !settings.skip_intro);
        if (!screen.ok(error)) return fail(error.empty() ? "cannot open the game data" : error);
        screen.set_sound(sound.get());
        // the volumes of the option page are those of funkflitzer.ini [sound]; leaving the options applies and keeps
        // them
        funk::Session& session = screen.flow().session();
        funk::connect_devices(
            session, runner.devices, [&window](int vk) { return window.key_down(vk); },
            [&window](int index) {
                return GetForegroundWindow() == window.handle() ? funk::read_joystick(index) : funk::JoystickState{};
            });
        session.original = settings.original;
        session.demo_allowed = !unattended && !o.autopilot;  // a demo would change the pictures of a scripted run
        runner.devices.bindings = session.bindings;
        runner.devices.tuning = session.prefs.tuning;
        session.prefs.set_volumes(settings.sound);
        screen.flow().on_prefs = [&](const funk::Prefs& p) {
            settings.sound = p.volumes();
            if (sound) sound->set_volumes(volumes_of(settings.sound));
            runner.devices.bindings = session.bindings;
            runner.devices.tuning = p.tuning;
            if (!unattended) funk::save_settings(ini, settings);
        };
        screen.blur_borders = d.blur_borders;
        funk::ui::InternalHost host;
        host.settings = [&] {
            funk::Settings now = settings;
            now.display.mode = window.mode();  // Alt+Enter changes it behind the back of the settings
            return now;
        };
        host.apply = [&](const funk::Settings& chosen) {
            settings = chosen;
            window.set_mode(settings.display.mode);
            screen.blur_borders = settings.display.blur_borders;
            runner.zoom = settings.display.zoom;
            performance.apply(settings.display);
            runner.devices.bindings = session.bindings;
            if (sound) sound->set_volumes(volumes_of(settings.sound));
            if (!unattended) funk::save_settings(ini, settings);
        };
        // Unseen the F10 menu stays shut, as nobody could close it; a test may ask for it.
        const bool menu_test = std::getenv("FUNKFLITZER_MENU_TEST") != nullptr;
        screen.enable_internal_menu(std::move(host), menu_test || (!funk::background_mode() && !o.autopilot));
        runner.menu = screen.internal();
        bool shot_done = o.shot.empty();
        std::string shown_page;
        int shown_w = 0, shown_h = 0;
        DWORD last_tick = GetTickCount();
        const DWORD began = last_tick;
        // the close box asks like the original (WM_CLOSE -> ShowExitDialog); during a race it leaves at once
        window.set_close_query([&] {
            if (runner.racing() || screen.quit()) return true;
            screen.flow().ask_quit();
            return false;
        });
        const auto keep_mode = [&] {
            if (!window.take_mode_changed() || unattended) return;
            settings.display.mode = window.mode();
            funk::save_settings(ini, settings);
        };
        while (window.pump_messages() && !screen.quit()) {
            const DWORD now = GetTickCount();
            if (o.seconds > 0 && funk::elapsed_ms(now, began) >= o.seconds * 1000.0) break;
            funk::WindowInput input = window.take_input();
            runner.devices.take(input);
            performance.take_keys(input);
            if (!settings.original) add_pad_keys(pad, window, screen, input);
            screen.update(input, funk::elapsed_ms(now, last_tick));
            last_tick = now;
            keep_mode();
            const int w = window.width(), h = window.height();
            const bool drawn = w > 0 && h > 0 && presenter->draw(screen.frame(w, h));
            if (drawn && (screen.flow().page() != shown_page || w != shown_w || h != shown_h)) {
                shown_page = screen.flow().page();
                shown_w = w;
                shown_h = h;
                log_page_controls(screen);
            }
            if (drawn && !shot_done) {
                funk::Image back;
                if (!presenter->read_back(back) || !funk::save_bmp(back, o.shot)) return fail("shot failed: " + o.shot);
                shot_done = true;
            }
            if (o.quit && shot_done) break;
            Sleep(drawn ? 1 : 15);
        }
        keep_mode();                      // of a race that ended with the close box
        window.set_close_query(nullptr);  // screen and runner go before the window
    } catch (const std::exception& e) {
        return fail(e.what());
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    Options o;
    std::string error;
    if (!parse(__argc, __wargv, o, error)) return fail(error);
    if (__argc <= 1) o.menu = true;  // started without switches (a double click): the main menu of the original
    const funk::GameFolder folder = funk::find_game_folder(
        {exe_dir(), ".", o.game, funk::load_launcher_game(data().ini)},
        [](const std::string& file) { return GetFileAttributesA(file.c_str()) != INVALID_FILE_ATTRIBUTES; });
    o.game = folder.path;
    dpi_aware();
    re::log_open(data().log);
    funk::log_start(folder, data());
    if (!o.import_music.empty()) return import_music(o);
    if (!o.menushot.empty()) {
        const std::string why = funk::ui::menu_shot(o.game, o.menushot, o.out);
        return why.empty() ? 0 : fail(why);
    }
    if (o.menu && !o.record.empty()) return funk::run_flow_record(flow_record_options(o));
    if (o.menu) return run_menu(o);
    if (o.race && !o.record.empty()) return run_race_record(o);
    if (o.race && (!o.simdump.empty() || !o.frames.empty() || !o.resync.empty() || !o.fncheck.empty()))
        return run_race_headless(o);
    return run_track_window(o);
}
