// funkflitzer on the Mac (native arm64) and Linux (SDL2 through anvil): the menus of the original and its races, the
// same engine as the Windows program (app/main.cpp); the window, the keys and the clock come from anvil::sdl and the
// C++ standard library.
//   funkflitzer [-game|-data <dir>]
//               [-menu [-save <dir>] [-skipintro] [-original] [-autopilot] [-press <list>]]
//               [-track <name>] [-cars <1..4>] [-laps <n>] [-aionly]
//               [-shot <file.bmp> [-steps <n>] [-throttle <0..1>] [-wheel <-1..1>]] [-seconds <n>] [-quit]
//               [-size <w>x<h>] [-seed <hex>] [-background]
// Without any argument, or with -menu, the main menu opens. The other calls race on one track at once: you drive with
// the arrows or W A S D, Space fires, Esc quits, the computer drives the other cars.
// -game (or -data) is the installed game (with the Data folder and RCRacers.ini): default the folder of the program,
// else the current folder, else the one of [launcher] in funkflitzer.ini, else ~/Games/funk-flitzer (core/folders.h).
// In the menus the keys of the controls page drive (W A S D and Space in the game's control1.ini), Esc leaves a race.
// Game pads drive in both kinds of race and work the menus (sdl_gamepad.h), except with -original.
// Alt+Enter (Option+Enter) switches full screen. Settings, players and keys go into funkflitzer.ini and save/ next to
// the program; an .app keeps them in ~/Library/Application Support/funkflitzer. -background opens no window on screen
// and no sound device, and reads and writes neither unless -save names a folder.
// -press is for unattended runs: a list like 0x837,0x70c,return,text:Ada,escape; a number clicks the control with that
// id, the menu takes one entry every 1.2 s. -shot in the menus writes the picture after the last one and ends.
// -seconds ends the window after that time (for tests), -quit after one second (-shot in the menus ends by itself).
// -shot with -track runs -steps logic steps without a window with the given input held and writes the race picture as a
// BMP.
#include <SDL.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>

#include "audio/cd_import.h"
#include "audio/sound_system.h"
#include "core/background.h"
#include "core/folders.h"
#include "core/settings.h"
#include "flow/players.h"
#include "gfx/hud.h"
#include "gfx/image.h"
#include "re/ci_path.h"
#include "re/log.h"
#include "re/sdl/audio_output.h"
#include "re/sdl/window.h"
#include "sdl_gamepad.h"
#include "sdl_input.h"
#include "sdl_race.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
#include "start_log.h"
#include "ui/menu_screen.h"
#include "ui/performance.h"
#include "world/track.h"

namespace {

struct Options {
    std::string game;
    std::string track = "frogpond";
    int cars = 4;
    int laps = 3;
    bool aionly = false;
    int width = 0, height = 0;        // 0: the largest whole multiple of the picture that fits the screen
    std::uint32_t seed = 0x00dc046e;  // g_random at the start of race state 5
    std::string shot;
    double seconds = 0;  // 0: until the window is closed
    int steps = 600;
    float throttle = 0.0f, wheel = 0.0f;
    bool quit = false;
    bool menu = false, autopilot = false, skipintro = false, original = false, cheats = false, seed_given = false;
    std::string save, press, import_music;
};

bool exists(const std::string& path) {
    return std::ifstream(re::ci_path(path)).good();
}

// The folder of the running program, "" if it cannot be told.
std::string program_dir() {
    char path[4096];
#ifdef __APPLE__
    std::uint32_t size = sizeof path;
    if (_NSGetExecutablePath(path, &size) != 0) return "";
#else
    const ssize_t length = readlink("/proc/self/exe", path, sizeof path - 1);
    if (length <= 0) return "";
    path[length] = 0;
#endif
    char real[4096];
    if (!realpath(path, real)) return "";
    const std::string full = real;
    return full.substr(0, full.find_last_of('/'));
}

// Where funkflitzer.ini and save/ are: next to the program. An .app is replaced on an update and signed as it is, so
// it keeps them in the user's Library.
std::string user_dir() {
    std::string dir = program_dir();
    const char* home = std::getenv("HOME");
    if (dir.find(".app/Contents/MacOS") == std::string::npos || !home) return dir;
    const std::string library = std::string(home) + "/Library/Application Support/funkflitzer";
    std::error_code ignored;  // a folder that cannot be made shows up when saving
    std::filesystem::create_directories(library, ignored);
    return library;
}

bool parse(int argc, char** argv, Options& o, std::string& error) {
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool has_value = i + 1 < argc;
        if (a == "-menu") {
            o.menu = true;
        } else if (a == "-autopilot") {
            o.autopilot = true;
        } else if (a == "-skipintro") {
            o.skipintro = true;
        } else if (a == "-cheats") {
            o.cheats = true;
        } else if (a == "-original") {
            o.original = true;
        } else if (a == "-import-music" && has_value) {
            o.import_music = argv[++i];
        } else if (a == "-save" && has_value) {
            o.save = argv[++i];
        } else if (a == "-press" && has_value) {
            o.press = argv[++i];
        } else if (a == "-aionly") {
            o.aionly = true;
        } else if (a == "-quit") {
            o.quit = true;
        } else if (a == "-background") {
            setenv("FUNKFLITZER_BACKGROUND", "1", 1);
        } else if ((a == "-game" || a == "-data") && has_value) {
            o.game = argv[++i];
        } else if (a == "-track" && has_value) {
            o.track = argv[++i];
        } else if (a == "-cars" && has_value) {
            o.cars = std::atoi(argv[++i]);
            if (o.cars < 1 || o.cars > 4) {
                error = "-cars wants 1 to 4";
                return false;
            }
        } else if (a == "-laps" && has_value) {
            o.laps = std::atoi(argv[++i]);
            if (o.laps < 1 || o.laps > 99) {
                error = "-laps wants 1 to 99";
                return false;
            }
        } else if (a == "-size" && has_value) {
            if (std::sscanf(argv[++i], "%dx%d", &o.width, &o.height) != 2 || o.width <= 0 || o.height <= 0) {
                error = "-size wants <w>x<h>";
                return false;
            }
        } else if (a == "-seed" && has_value) {
            o.seed = static_cast<std::uint32_t>(std::strtoul(argv[++i], nullptr, 16));
            o.seed_given = true;
        } else if (a == "-shot" && has_value) {
            o.shot = argv[++i];
        } else if (a == "-seconds" && has_value) {
            o.seconds = std::strtod(argv[++i], nullptr);
        } else if (a == "-steps" && has_value) {
            o.steps = std::atoi(argv[++i]);
        } else if (a == "-throttle" && has_value) {
            o.throttle = std::strtof(argv[++i], nullptr);
        } else if (a == "-wheel" && has_value) {
            o.wheel = std::strtof(argv[++i], nullptr);
        } else {
            error = "missing value or unknown switch: " + a;
            return false;
        }
    }
    if (o.quit && o.shot.empty() && o.seconds <= 0) o.seconds = 1;  // the launcher: the menus come up once and end
    if (argc <= 1) o.menu = true;  // started without switches: the main menu of the original
    return true;
}

funk::GameFolder game_folder(const std::string& given) {
    std::string remembered = funk::load_launcher_game(user_dir() + "/funkflitzer.ini");
    const char* home = std::getenv("HOME");
    if (remembered.empty() && home) remembered = std::string(home) + "/Games/funk-flitzer";
    return funk::find_game_folder({program_dir(), ".", given, remembered}, exists);
}

int fail(const std::string& message) {
    re::log_line("error: %s", message.c_str());
    if (!funk::background_mode()) re::sdl::show_error_box("Funk-Flitzer", message.c_str());
    return 1;
}

bool start_race(const Options& o, funk::sim::RaceSim& sim, std::string& error) {
    funk::sim::SimOptions options;
    options.game_dir = o.game;
    options.track = o.track;
    options.seed = o.seed;
    options.vehicle_count = o.cars;
    options.laps = o.laps;
    options.human = !o.aionly;
    // the profile of player 1; a seat without a name gets the one Profile::Register would give it
    const std::string name = funk::PlayerBook(o.game, "").load(1).name;
    options.human_name = name.empty() ? funk::PlayerBook::default_name(1) : name;
    options.human_levels = {4, 4, 4};  // the car of the computer drivers
    return sim.load(options, error);
}

// The two axes of the -shot switches as held keys.
funk::sim::DriverKeys held_keys(float throttle, float wheel) {
    funk::sim::DriverKeys keys;
    keys.accelerate = throttle > 0;
    keys.accelerate_value = throttle;
    keys.brake = throttle < 0;
    keys.brake_value = -throttle;
    keys.left = wheel < 0;
    keys.left_value = -wheel;
    keys.right = wheel > 0;
    keys.right_value = wheel;
    return keys;
}

// -shot with -track: no window, the input held for all steps, the picture of the last step.
int run_shot(const Options& o) {
    funk::sim::RaceSim sim;
    std::string error;
    if (!start_race(o, sim, error)) return fail(error);
    funk::Track track;
    if (!funk::load_track(o.game + "/Data", o.track, track, error)) return fail(error);
    funk::HudFonts fonts;
    if (!fonts.load(o.game + "/Data", error)) return fail(error);
    funk::sim::RacePicture picture(sim, track, o.game + "/Data");
    picture.settle();
    for (int step = 0; step < o.steps; ++step) {
        if (!o.aionly) sim.vehicles[sim.player()].on_input(held_keys(o.throttle, o.wheel));
        sim.step();
        picture.follow();
    }
    const funk::Image image = funk::race_frame(picture, track, &fonts, sim, true);
    if (!funk::save_bmp(image, o.shot)) return fail("cannot write " + o.shot);
    const funk::sim::Vehicle& car = sim.vehicles[sim.player()];
    re::log_line("shot %s: step %d, lap %u, waypoint %d, place %u, position %.1f %.1f %.1f", o.shot.c_str(), o.steps,
                 car.lap, car.waypoint, car.rank, car.position.x, car.position.y, car.position.z);
    return 0;
}

re::sdl::AudioOutput::RenderFn mixer_of(funk::audio::SoundSystem& sound, std::atomic<int>& peak) {
    return [&sound, &peak](std::int16_t* out, std::size_t frames) {
        sound.mix(out, frames);
        for (std::size_t i = 0; i < frames * 2; ++i) peak = std::max(peak.load(), std::abs(static_cast<int>(out[i])));
    };
}

// VSync of funkflitzer.ini. anvil's set_vsync is for its OpenGL windows, this one shows images with the SDL renderer.
void set_vsync(re::sdl::Window& window, bool on) {
    if (funk::background_mode()) return;
    SDL_Renderer* renderer = SDL_GetRenderer(static_cast<SDL_Window*>(window.native_handle()));
    if (SDL_RenderSetVSync(renderer, on ? 1 : 0) != 0) re::log_line("vsync: %s", SDL_GetError());
}

int run_window(const Options& o) {
    funk::sim::RaceSim sim;
    std::string error;
    if (!start_race(o, sim, error)) return fail(error);
    funk::Track track;
    if (!funk::load_track(o.game + "/Data", o.track, track, error)) return fail(error);
    funk::HudFonts fonts;
    if (!fonts.load(o.game + "/Data", error)) return fail(error);
    funk::sim::RacePicture picture(sim, track, o.game + "/Data");
    picture.settle();
    const funk::Settings settings = funk::load_settings(user_dir() + "/funkflitzer.ini");

    int width = o.width, height = o.height;
    if (width <= 0) {
        // sizes are real pixels: on a Retina screen the window is half as large in points
        const int scale =
            re::sdl::Window::fitting_scale(picture.view_width, picture.view_height, "FUNKFLITZER_BACKGROUND");
        width = picture.view_width * scale;
        height = picture.view_height * scale;
    }
    re::sdl::Window window("Funk-Flitzer", width, height, nullptr, "FUNKFLITZER_BACKGROUND");
    re::log_line("window %dx%d pixels for the %dx%d picture", window.width(), window.height(), picture.view_width,
                 picture.view_height);
    window.set_presentation(false, false);  // the whole picture at the window size, black borders
    window.set_content_size(picture.view_width, picture.view_height);
    set_vsync(window, settings.display.vsync);

    funk::audio::SoundSystem sound(o.game, funk::volumes_of(settings.sound));
    sound.begin_race(o.track, sim.game_ini.get_int(sim.track_name, "MusicID", 0));
    std::atomic<int> peak{0};  // of everything mixed, for the log
    // declared after the sound system: the device stops pulling before that goes
    const re::sdl::AudioOutput output(funk::audio::kMixRate, mixer_of(sound, peak),
                                      re::AudioOutputOptions{"FUNKFLITZER_BACKGROUND"});

    std::optional<funk::SdlGamepad> pad;
    const bool original = o.original || settings.original;
    if (!original) pad.emplace();
    funk::SdlRaceWindow race_window(window, nullptr, pad ? &*pad : nullptr, nullptr);
    funk::RaceLoopOptions options;
    options.sound = &sound;
    options.zoom = original ? nullptr : &settings.display.zoom;
    options.fonts = &fonts;
    options.seconds = o.seconds;
    funk::run_race_loop(race_window, sim, picture, track, options);
    re::log_line("sound: peak %d of 32768", peak.load());
    return 0;
}

// -press: the entries of the list as SDL events, as if somebody clicked and typed.
void press_event(const std::string& entry, re::sdl::Window& window, funk::SdlInput& input,
                 funk::ui::MenuScreen& screen) {
    SDL_Event e = {};
    if (entry.rfind("text:", 0) == 0) {
        e.type = SDL_TEXTINPUT;
        std::snprintf(e.text.text, sizeof e.text.text, "%s", entry.c_str() + 5);
        input.handle(e);
        return;
    }
    if (entry.rfind("0x", 0) == 0) {
        const int id = static_cast<int>(std::strtol(entry.c_str(), nullptr, 16));
        const funk::ui::Control* c = screen.flow().current().page().find(id);
        if (c == nullptr) {
            re::log_line("press %s: not on %s", entry.c_str(), screen.flow().page().c_str());
            return;
        }
        int x = 0, y = 0, points_w = 0, points_h = 0;
        screen.to_window(c->x + c->width / 2, c->y + c->height / 2, x, y);
        SDL_GetWindowSize(static_cast<SDL_Window*>(window.native_handle()), &points_w, &points_h);
        x = x * points_w / window.width();  // events are in points, the window in pixels
        y = y * points_h / window.height();
        e.type = SDL_MOUSEMOTION;
        e.motion.x = x;
        e.motion.y = y;
        SDL_PushEvent(&e);
        e = {};
        e.button.button = SDL_BUTTON_LEFT;
        e.button.clicks = 1;
        e.button.x = x;
        e.button.y = y;
        e.type = SDL_MOUSEBUTTONDOWN;
        SDL_PushEvent(&e);
        e.type = SDL_MOUSEBUTTONUP;
        SDL_PushEvent(&e);
        return;
    }
    const SDL_Keycode key = SDL_GetKeyFromName(entry.c_str());
    if (key == SDLK_UNKNOWN) {
        re::log_line("press %s: no such key", entry.c_str());
        return;
    }
    e.key.keysym.sym = key;
    e.type = SDL_KEYDOWN;
    SDL_PushEvent(&e);
    e.type = SDL_KEYUP;
    SDL_PushEvent(&e);
}

// The menus of the original in the window: from the main menu to the races, the cup and the options.
int run_menu(const Options& o) {
    const bool unattended = !o.shot.empty() || funk::background_mode();
    const std::string dir = user_dir();
    const std::string ini = dir + "/funkflitzer.ini";
    funk::Settings settings = unattended ? funk::Settings{} : funk::load_settings(ini);
    if (o.original) {
        settings.original = true;
    }
    if (settings.original) settings.skip_intro = false;  // the films play as in the original; -skipintro still skips
    if (o.skipintro) settings.skip_intro = true;
    if (o.cheats) settings.cheats = true;

    // the window size of funkflitzer.ini as in the Windows program; unattended runs keep the multiple of 800 x 600
    int width = o.width, height = o.height;
    if (width <= 0 && !unattended) width = settings.display.width, height = settings.display.height;
    if (width <= 0) {
        const int scale = re::sdl::Window::fitting_scale(800, 600, "FUNKFLITZER_BACKGROUND");
        width = 800 * scale;
        height = 600 * scale;
    }
    funk::Performance performance(unattended, o.autopilot);  // before the window that draws it
    performance.apply(settings.display);
    performance.store = [&](re::perf::Level level) {
        settings.display.performance = level;
        if (!unattended) funk::save_settings(ini, settings);
    };
    // else SDL turns SIGINT and SIGTERM into SDL_QUIT, and Ctrl+C or kill would only open the exit question
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    re::sdl::Window window("Funk-Flitzer", width, height, nullptr, "FUNKFLITZER_BACKGROUND");
    window.set_overlay(&performance.display);
    set_vsync(window, settings.display.vsync);
    window.set_presentation(false, false);
    window.set_escape_closes(false);  // Esc is "back" in the menus
    window.set_mode(settings.display.mode == funk::WindowMode::Borderless ? re::WindowMode::Borderless
                                                                          : re::WindowMode::Windowed);

    funk::audio::SoundSystem sound(o.game, funk::volumes_of(settings.sound));
    std::atomic<int> peak{0};
    const re::sdl::AudioOutput output(funk::audio::kMixRate, mixer_of(sound, peak),
                                      re::AudioOutputOptions{"FUNKFLITZER_BACKGROUND"});

    funk::SdlInput input;
    std::optional<funk::SdlGamepad> pad;  // in the menus too: the pad and the stick are the arrows, A Return, B Escape
    if (!settings.original) pad.emplace();
    funk::SdlRaceRunner runner(window, input, sound, o.game, o.autopilot);
    runner.pad = pad ? &*pad : nullptr;
    runner.performance = &performance;
    runner.zoom = settings.display.zoom;
    runner.original = settings.original;
    using Clock = std::chrono::steady_clock;
    runner.seed = o.seed_given ? o.seed : static_cast<std::uint32_t>(Clock::now().time_since_epoch().count());
    // players, settings of the option pages and bound keys; never the game folder
    const std::string save = !o.save.empty() || unattended ? o.save : dir + "/save";
    funk::SdlJoysticks joysticks;  // of the controls page; the race window has its own
    re::log_line("step: opening the game data");
    funk::ui::MenuScreen screen(o.game, save, &runner, !settings.skip_intro);
    std::string error;
    if (!screen.ok(error)) return fail(error.empty() ? "cannot open the game data" : error);
    screen.set_sound(&sound);
    screen.blur_borders = settings.display.blur_borders;
    funk::ui::InternalHost host;
    host.settings = [&] {
        funk::Settings now = settings;
        now.display.mode =
            window.mode() == re::WindowMode::Windowed ? funk::WindowMode::Windowed : funk::WindowMode::Borderless;
        return now;
    };
    host.apply = [&](const funk::Settings& chosen) {
        settings = chosen;
        window.set_mode(settings.display.mode == funk::WindowMode::Borderless ? re::WindowMode::Borderless
                                                                              : re::WindowMode::Windowed);
        screen.blur_borders = settings.display.blur_borders;
        runner.zoom = settings.display.zoom;
        performance.apply(settings.display);
        runner.devices.bindings = screen.flow().session().bindings;
        sound.set_volumes(funk::volumes_of(settings.sound));
        if (!unattended) funk::save_settings(ini, settings);
    };
    // Unseen the F10 menu stays shut, as nobody could close it; a test may ask for it.
    const bool menu_test = std::getenv("FUNKFLITZER_MENU_TEST") != nullptr;
    screen.enable_internal_menu(std::move(host), menu_test || (!funk::background_mode() && !o.autopilot));
    runner.menu = screen.internal();

    funk::Session& session = screen.flow().session();
    funk::connect_devices(
        session, runner.devices, [&window](int vk) { return window.key_down(vk); },
        [&](int index) { return joysticks.read(window, static_cast<std::size_t>(index)); });
    session.original = settings.original;
    // a demo would change the pictures of a scripted run
    session.demo_allowed = !unattended && !o.autopilot && !o.quit && o.press.empty();
    runner.devices.bindings = session.bindings;
    runner.devices.tuning = session.prefs.tuning;
    session.prefs.set_volumes(settings.sound);
    screen.flow().on_prefs = [&](const funk::Prefs& p) {
        settings.sound = p.volumes();
        runner.devices.bindings = session.bindings;
        runner.devices.tuning = p.tuning;
        sound.set_volumes(funk::volumes_of(settings.sound));
        if (!unattended) funk::save_settings(ini, settings);
    };

    window.set_event_hook(
        [&](const void* event) { return funk::hold_close_request(event, screen.flow(), runner.racing()); });

    std::vector<std::string> script;
    std::istringstream list(o.press);
    for (std::string entry; std::getline(list, entry, ',');) script.push_back(entry);
    std::size_t pressed = 0;
    const std::chrono::milliseconds pause{1200};  // long enough for a page to open

    const Clock::time_point began = Clock::now();
    Clock::time_point next_press = began + pause;
    long long passed = 0, pictures = 0;
    std::chrono::nanoseconds drawing{0};
    std::string shown_page;
    while (window.pump_messages() && !screen.quit()) {
        const Clock::time_point now = Clock::now();
        if (o.seconds > 0 && std::chrono::duration<double>(now - began).count() >= o.seconds) break;
        const long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - began).count();
        funk::WindowInput frame_input = input.take(window);
        runner.devices.take(frame_input);
        performance.take_keys(frame_input);
        if (pad) {
            const std::vector<int> keys = pad->menu_keys(window);
            // the same device may be what a field of the controls page waits for
            if (!screen.flow().current().wants_joystick()) {
                for (const int vk : keys) frame_input.keys.push_back({vk, 0, false, false});
            }
        }
        screen.update(frame_input, static_cast<std::uint32_t>(ms - passed));
        passed = ms;
        if (window.take_mode_changed() && !unattended) {
            settings.display.mode =
                window.mode() == re::WindowMode::Windowed ? funk::WindowMode::Windowed : funk::WindowMode::Borderless;
            funk::save_settings(ini, settings);
        }
        const Clock::time_point drawing_began = Clock::now();
        const funk::Image frame = screen.frame(window.width(), window.height());
        performance.display.frame();
        window.present(frame.pixels.data(), frame.width, frame.height);
        drawing += Clock::now() - drawing_began;
        ++pictures;
        if (screen.flow().page() != shown_page) {
            shown_page = screen.flow().page();
            re::log_line("menu page %s", shown_page.c_str());
        }
        if ((!script.empty() || !o.shot.empty()) && Clock::now() >= next_press) {
            if (pressed < script.size()) {
                press_event(script[pressed++], window, input, screen);
                next_press = Clock::now() + pause;
            } else if (!o.shot.empty()) {
                if (!funk::save_bmp(frame, o.shot)) return fail("cannot write " + o.shot);
                re::log_line("shot %s of %s", o.shot.c_str(), shown_page.c_str());
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    window.set_event_hook(nullptr);  // screen and runner go before the window
    if (pictures > 0) {
        re::log_line("menus: %lld pictures, %.2f ms each, %dx%d", pictures,
                     std::chrono::duration<double, std::milli>(drawing).count() / static_cast<double>(pictures),
                     window.width(), window.height());
    }
    re::log_line("sound: peak %d of 32768", peak.load());
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    Options o;
    std::string error;
    if (!parse(argc, argv, o, error)) return fail(error);
#ifdef __APPLE__
    // the log goes where the Mac keeps logs, not into the game folder (the installation test reads every file in there)
    const char* home = std::getenv("HOME");
    re::log_open(std::string(home ? home : ".") + "/Library/Logs/funkflitzer.log");
#else
    re::log_open(program_dir() + "/funkflitzer.log");  // beside the program, as on Windows
#endif
    const funk::GameFolder folder = game_folder(o.game);
    o.game = folder.path;
    funk::log_start(folder);
    if (!o.import_music.empty()) {
        const funk::audio::CdImport done = funk::audio::import_cue(o.import_music, o.game);
        re::log_line("music from %s: %d tracks copied, %d already there", o.import_music.c_str(), done.written,
                     done.kept);
        return done.error.empty() ? 0 : fail("music: " + done.error);
    }
    if (o.menu) return run_menu(o);
    return o.shot.empty() ? run_window(o) : run_shot(o);
}
