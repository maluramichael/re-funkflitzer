// funkflitzer on the Mac (native arm64, SDL2 through anvil): a race on one track, you drive vehicle 0 with the keys,
// the computer drives the others. The same simulation and race picture as the Windows program (app/main.cpp), the
// window, the keys and the clock come from anvil::sdl and the C++ standard library.
//   funkflitzer [-game <dir>] [-track <name>] [-cars <1..4>] [-laps <n>] [-aionly] [-size <w>x<h>] [-seed <hex>]
//               [-shot <file.bmp> -steps <n> [-throttle <0..1>] [-wheel <-1..1>]] [-seconds <n>] [-background]
// -game is the installed game (with the Data folder and RCRacers.ini): default the folder of the program, else the
// current folder, else ~/Games/funk-flitzer. Without any argument a race of 3 laps starts at once.
// Keys: arrows or W A S D drive, Alt+Enter (Option+Enter) full screen, Esc quits.
// -seconds ends the race window after that time (for tests). -shot runs -steps logic steps without a window with the given input held and writes the race picture as a BMP.
#include <mach-o/dyld.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <thread>

#include "core/background.h"
#include "gfx/hud.h"
#include "gfx/image.h"
#include "re/log.h"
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
    int width = 0, height = 0;  // 0: the largest whole multiple of the picture that fits the screen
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

std::string clock_text(std::uint32_t frames) {
    const std::uint32_t ms = frames * 16;  // the original runs a logic step every 16 ms
    char text[32];
    std::snprintf(text, sizeof text, "%u:%02u.%01u", ms / 60000, ms / 1000 % 60, ms / 100 % 10);
    return text;
}

// What the race shows besides the picture: lap, place, time and the start lights.
void draw_hud(funk::Image& image, const funk::sim::RaceSim& sim, const funk::sim::Vehicle& car) {
    const int scale = image.height >= 500 ? 2 : 1;
    const int margin = 8 * scale;
    const int laps = sim.race.laps;
    const int lap_now = car.lap + 1 > static_cast<unsigned>(laps) ? laps : static_cast<int>(car.lap) + 1;
    funk::draw_text(image, margin, margin, "RUNDE " + std::to_string(lap_now) + "/" + std::to_string(laps), scale,
                    0xFFFFFFFFu);
    funk::draw_text(image, margin, margin + 10 * scale,
                    "PLATZ " + std::to_string(car.rank) + "/" + std::to_string(sim.vehicles.size()), scale,
                    0xFFFFE040u);
    funk::draw_text(image, margin, margin + 20 * scale, "ZEIT " + clock_text(sim.race_time), scale, 0xFFFFFFFFu);

    std::string big;
    if (car.is_finished()) {
        big = "ZIEL! PLATZ " + std::to_string(car.view_rank);
    } else if (sim.sign_active) {
        static const char* const lights[] = {"3", "2", "1", "LOS!"};
        const int n = sim.sign_no < 0 ? 0 : (sim.sign_no > 3 ? 3 : sim.sign_no);
        big = lights[n];
    }
    if (!big.empty()) {
        const int big_scale = scale * 4;
        funk::draw_text(image, (image.width - funk::text_width(big, big_scale)) / 2, image.height / 4, big, big_scale,
                        0xFFFFFFFFu);
    }
}

bool start_race(const Options& o, funk::sim::RaceSim& sim, std::string& error) {
    funk::sim::SimOptions options;
    options.game_dir = o.game;
    options.track = o.track;
    options.seed = o.seed;
    options.vehicle_count = o.cars;
    options.laps = o.laps;
    options.human_first = !o.aionly;
    return sim.load(options, error);
}

// -shot: no window, the input held for all steps, the picture of the last step.
int run_shot(const Options& o) {
    funk::sim::RaceSim sim;
    std::string error;
    if (!start_race(o, sim, error)) return fail(error);
    funk::Track track;
    if (!funk::load_track(o.game + "/Data", o.track, track, error)) return fail(error);
    funk::sim::RacePicture picture(sim, track, o.game + "/Data");
    picture.settle();
    for (int step = 0; step < o.steps; ++step) {
        if (!o.aionly) sim.vehicles[0].set_input(o.throttle, o.wheel);
        sim.step();
        picture.follow();
    }
    funk::Image image = to_image(picture.render(), track.palette);
    draw_hud(image, sim, sim.vehicles[0]);
    if (!funk::save_bmp(image, o.shot)) return fail("cannot write " + o.shot);
    const funk::sim::Vehicle& car = sim.vehicles[0];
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
    funk::sim::RacePicture picture(sim, track, o.game + "/Data");
    picture.settle();

    int width = o.width, height = o.height;
    if (width <= 0) {
        // sizes are real pixels: on a Retina screen the window is half as large in points
        const int scale = re::sdl::Window::fitting_scale(picture.view_width, picture.view_height, "FUNKFLITZER_BACKGROUND");
        width = picture.view_width * scale;
        height = picture.view_height * scale;
    }
    re::sdl::Window window("Funk-Flitzer", width, height, nullptr, "FUNKFLITZER_BACKGROUND");
    re::log_line("window %dx%d pixels for the %dx%d picture", window.width(), window.height(), picture.view_width,
                 picture.view_height);
    window.set_presentation(false, false);  // the whole picture at the window size, black borders
    window.set_content_size(picture.view_width, picture.view_height);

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

        bool stepped = false;
        while (owed >= step_time) {
            if (!o.aionly) {
                const bool up = window.key_down(re::kVkUp) || window.key_down('W');
                const bool down = window.key_down(re::kVkDown) || window.key_down('S');
                const bool left = window.key_down(re::kVkLeft) || window.key_down('A');
                const bool right = window.key_down(re::kVkRight) || window.key_down('D');
                // OnInput: accelerate +1, brake -1, left gives wheel -1, right +1
                sim.vehicles[0].set_input(static_cast<float>(up) - static_cast<float>(down),
                                          static_cast<float>(right) - static_cast<float>(left));
            }
            sim.step();
            picture.follow();
            owed -= step_time;
            stepped = true;
        }
        if (stepped) {
            const Clock::time_point drawing_began = Clock::now();
            funk::Image image = to_image(picture.render(), track.palette);
            draw_hud(image, sim, sim.vehicles[0]);
            window.present(image.pixels.data(), image.width, image.height);
            drawing += Clock::now() - drawing_began;
            ++pictures;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    if (pictures > 0) {
        re::log_line("%d pictures in %.1f s, %.2f ms each; vehicle 0: lap %u, place %u", pictures,
                     std::chrono::duration<double>(Clock::now() - began).count(),
                     std::chrono::duration<double, std::milli>(drawing).count() / pictures, sim.vehicles[0].lap,
                     sim.vehicles[0].rank);
    }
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
