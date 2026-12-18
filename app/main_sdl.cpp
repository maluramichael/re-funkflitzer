// funkflitzer on the Mac (native arm64, SDL2 through anvil): a race on one track, you drive your car with the keys,
// the computer drives the others. The same simulation, race picture and sound as the Windows program (app/main.cpp),
// the window, the keys and the clock come from anvil::sdl and the C++ standard library.
//   funkflitzer [-game <dir>] [-track <name>] [-cars <1..4>] [-laps <n>] [-aionly] [-size <w>x<h>] [-seed <hex>]
//               [-shot <file.bmp> -steps <n> [-throttle <0..1>] [-wheel <-1..1>]] [-seconds <n>] [-background]
// -game is the installed game (with the Data folder and RCRacers.ini): default the folder of the program, else the
// current folder, else ~/Games/funk-flitzer. Without any argument a race of 3 laps starts at once.
// Keys: arrows or W A S D drive, Space fires, Alt+Enter (Option+Enter) full screen, Esc quits.
// -seconds ends the race window after that time (for tests). -shot runs -steps logic steps without a window with the
// given input held and writes the race picture as a BMP.
// The driver is player 1 of the game: [Player] of RCRacers.ini and player/<name>.dat.
// The volumes are [sound] of funkflitzer.ini next to the program. -background opens no window on screen and no sound
// device.
#include <mach-o/dyld.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <thread>

#include "audio/sound_system.h"
#include "core/background.h"
#include "core/settings.h"
#include "flow/players.h"
#include "gfx/hud.h"
#include "gfx/image.h"
#include "re/log.h"
#include "re/sdl/audio_output.h"
#include "re/sdl/window.h"
#include "re/vk.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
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
};

bool exists(const std::string& path) {
    return std::ifstream(path).good();
}

// The folder of the running program, "" if it cannot be told.
std::string program_dir() {
    char path[4096];
    std::uint32_t size = sizeof path;
    if (_NSGetExecutablePath(path, &size) != 0) return "";
    char real[4096];
    if (!realpath(path, real)) return "";
    const std::string full = real;
    return full.substr(0, full.find_last_of('/'));
}

bool parse(int argc, char** argv, Options& o, std::string& error) {
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool has_value = i + 1 < argc;
        if (a == "-aionly") {
            o.aionly = true;
        } else if (a == "-background") {
            setenv("FUNKFLITZER_BACKGROUND", "1", 1);
        } else if (a == "-game" && has_value) {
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
    if (o.game.empty()) {
        // without arguments the game data lies next to the program; else the current folder, else ~/Games/funk-flitzer
        const char* home = std::getenv("HOME");
        const std::string beside = program_dir();
        if (!beside.empty() && exists(beside + "/Data/main.rbx")) {
            o.game = beside;
        } else if (exists("Data/main.rbx") || !home) {
            o.game = ".";
        } else {
            o.game = std::string(home) + "/Games/funk-flitzer";
        }
    }
    return true;
}

int fail(const std::string& message) {
    re::log_line("error: %s", message.c_str());
    if (!funk::background_mode()) re::sdl::show_error_box("Funk-Flitzer", message.c_str());
    return 1;
}

funk::Image to_image(const funk::Surface& surface, const funk::Palette& palette) {
    funk::Image image(surface.width, surface.height);
    for (std::size_t i = 0; i < image.pixels.size(); ++i) image.pixels[i] = palette[surface.pixels[i]] | 0xFF000000u;
    return image;
}

// FormatTime of the original: the race time is counted in frames of 1/60 s.
std::string clock_text(std::uint32_t frames) {
    const unsigned hundredths = frames % 60 * 100 / 60;
    unsigned seconds = frames / 60;
    const unsigned minutes = seconds / 60;
    seconds %= 60;
    char text[48];
    if (minutes) {
        std::snprintf(text, sizeof text, "Zeit: %u:%02u:%02u", minutes, seconds, hundredths);
    } else {
        std::snprintf(text, sizeof text, "Zeit: %u:%02u", seconds, hundredths);
    }
    return text;
}

// What the race shows besides the picture, like Vehicles::DrawStatus and DrawTime: the name and the lap and place of
// the driver in the colour of the car at the top left, the time at the top in the middle, "Letzte Runde" blinking in
// the last lap. The finish is one large message in the middle; the start sign is part of the race picture.
void draw_hud(funk::Image& image, const funk::HudFonts& fonts, const funk::sim::RaceSim& sim,
              const funk::sim::Vehicle& car) {
    static const int kVehicleColors[4] = {11, 15, 10, 12};  // g_vehicleColors
    const std::uint32_t color = funk::fixed_color(kVehicleColors[car.index & 3]);
    const std::uint32_t white = funk::fixed_color(16);
    const int line_height = fonts.name.height - 2;
    funk::print(image, fonts.name, car.view_name, 5, 5, color);
    if (!car.is_finished()) {
        const int laps = sim.race.laps;
        char text[64];
        if (sim.vehicles.size() == 1) {
            std::snprintf(text, sizeof text, "Runde: %u/%d", car.lap + 1, laps);
        } else {
            std::snprintf(text, sizeof text, "Runde: %u/%d  Pos.: %u/%zu", car.lap + 1, laps, car.rank,
                          sim.vehicles.size());
        }
        funk::print(image, fonts.status, text, 5, 5 + line_height, color);
    }

    const int center = (image.width - funk::text_width(fonts.status, "Time: 00:00")) / 2;
    funk::print(image, fonts.status, clock_text(sim.race_time), center + 7, 5, white);
    const bool blink = (sim.frames >> 4) & 1;
    if (blink && car.lap + 1 == static_cast<unsigned>(sim.race.laps) && !car.is_finished()) {
        funk::print(image, fonts.status, "Letzte Runde",
                    (image.width - funk::text_width(fonts.status, "Letzte Runde")) / 2, fonts.status.height + 6, white);
    }

    if (car.is_finished()) {
        funk::print(image, fonts.large, "Ziel! Platz " + std::to_string(car.view_rank), 0, image.height / 4, white);
    }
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

// -shot: no window, the input held for all steps, the picture of the last step.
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
    funk::Image image = to_image(picture.render(), track.palette);
    draw_hud(image, fonts, sim, sim.vehicles[sim.player()]);
    if (!funk::save_bmp(image, o.shot)) return fail("cannot write " + o.shot);
    const funk::sim::Vehicle& car = sim.vehicles[sim.player()];
    re::log_line("shot %s: step %d, lap %u, waypoint %d, place %u, position %.1f %.1f %.1f", o.shot.c_str(), o.steps,
                 car.lap, car.waypoint, car.rank, car.position.x, car.position.y, car.position.z);
    return 0;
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

    const funk::Settings settings = funk::load_settings(program_dir() + "/funkflitzer.ini");
    funk::audio::SoundSystem sound(o.game, funk::volumes_of(settings.sound));
    sim.sound.enabled = true;
    sim.sound.loudness = [&picture](float x, float y, float z) { return picture.loudness(funk::Vec3{x, y, z}); };
    sim.sound.announcer_done = [&sound] { return sound.announcer_done(); };
    sound.begin_race(o.track, sim.game_ini.get_int(sim.track_name, "MusicID", 0));
    std::atomic<int> peak{0};  // of everything mixed, for the log
    // declared after the sound system: the device stops pulling before that goes
    const re::sdl::AudioOutput output(
        funk::audio::kMixRate,
        [&sound, &peak](std::int16_t* out, std::size_t frames) {
            sound.mix(out, frames);
            for (std::size_t i = 0; i < frames * 2; ++i)
                peak = std::max(peak.load(), std::abs(static_cast<int>(out[i])));
        },
        "FUNKFLITZER_BACKGROUND");

    using Clock = std::chrono::steady_clock;
    const Clock::time_point began = Clock::now();
    Clock::time_point last = began;
    std::chrono::nanoseconds owed{0}, drawing{0};
    int pictures = 0;
    const std::chrono::milliseconds step_time{16};  // the original runs a logic step every 16 ms
    while (window.pump_messages()) {
        const Clock::time_point now = Clock::now();
        if (o.seconds > 0 && std::chrono::duration<double>(now - began).count() >= o.seconds) break;
        owed += now - last;
        last = now;
        if (owed > step_time * 10) owed = step_time * 10;  // after a pause the race does not run to catch up

        // OnInput: once per frame before the steps, as in the original
        if (!o.aionly) {
            funk::sim::DriverKeys keys;
            keys.accelerate = window.key_down(re::kVkUp) || window.key_down('W');
            keys.brake = window.key_down(re::kVkDown) || window.key_down('S');
            keys.left = window.key_down(re::kVkLeft) || window.key_down('A');
            keys.right = window.key_down(re::kVkRight) || window.key_down('D');
            keys.fire = window.key_down(re::kVkSpace);
            sim.vehicles[sim.player()].on_input(keys);
        }

        bool stepped = false;
        while (owed >= step_time) {
            sim.step();
            picture.follow();
            owed -= step_time;
            stepped = true;
            sound.apply(sim.sound.take());
        }
        if (stepped) {
            const Clock::time_point drawing_began = Clock::now();
            funk::Image image = to_image(picture.render(), track.palette);
            draw_hud(image, fonts, sim, sim.vehicles[sim.player()]);
            window.present(image.pixels.data(), image.width, image.height);
            drawing += Clock::now() - drawing_began;
            ++pictures;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    if (pictures > 0) {
        re::log_line("%d pictures in %.1f s, %.2f ms each; player: lap %u, place %u", pictures,
                     std::chrono::duration<double>(Clock::now() - began).count(),
                     std::chrono::duration<double, std::milli>(drawing).count() / pictures,
                     sim.vehicles[sim.player()].lap, sim.vehicles[sim.player()].rank);
    }
    re::log_line("sound: peak %d of 32768", peak.load());
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    Options o;
    std::string error;
    if (!parse(argc, argv, o, error)) return fail(error);
    // the log goes where the Mac keeps logs, not into the game folder (the installation test reads every file in there)
    const char* home = std::getenv("HOME");
    re::log_open(std::string(home ? home : ".") + "/Library/Logs/funkflitzer.log");
    return o.shot.empty() ? run_window(o) : run_shot(o);
}
