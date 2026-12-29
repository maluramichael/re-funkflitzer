#include "sdl_race.h"

#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>

#include "gfx/letterbox.h"
#include "gfx/view.h"
#include "re/log.h"
#include "re/vk.h"
#include "sim/blend.h"
#include "sim/race_hud.h"
#include "sim/race_runner.h"

namespace funk {

namespace {

// OnInput: the keys and pads of the human cars, once per frame before the steps, as in the original
void steer(const re::sdl::Window& window, sim::RaceSim& race, const std::array<KeyBindings, 2>* keys, SdlGamepad* pad) {
    const std::vector<int> players = race.players();
    for (std::size_t seat = 0; seat < players.size() && seat < 2; seat++) {
        sim::Vehicle& car = race.vehicles[static_cast<std::size_t>(players[seat])];
        if (car.control == 2) continue;  // the autopilot drives it
        const PadButtons held = pad != nullptr ? pad->read(window, seat) : PadButtons{};
        car.on_input(driver_keys(window, keys != nullptr ? &(*keys)[seat] : nullptr, held));
    }
}

}  // namespace

sim::DriverKeys driver_keys(const re::sdl::Window& window, const KeyBindings* keys, const PadButtons& pad) {
    const auto down = [&window](int vk) { return window.key_down(vk); };
    const auto merge = [](bool key, float pad_value, bool& held, float& value) {
        held = key || pad_value > 0.0f;
        value = key ? 1.0f : pad_value;
    };
    const auto pressed = [&](const auto& bound, int arrow, int letter) {
        return keys != nullptr ? KeyBindings::down(bound(*keys), down) : down(arrow) || down(letter);
    };
    sim::DriverKeys driver;
    merge(pressed([](const KeyBindings& k) { return k.accelerate; }, re::kVkUp, 'W'), pad.accelerate_value,
          driver.accelerate, driver.accelerate_value);
    merge(pressed([](const KeyBindings& k) { return k.brake; }, re::kVkDown, 'S'), pad.brake_value, driver.brake,
          driver.brake_value);
    merge(pressed([](const KeyBindings& k) { return k.turn_left; }, re::kVkLeft, 'A'), pad.left_value, driver.left,
          driver.left_value);
    merge(pressed([](const KeyBindings& k) { return k.turn_right; }, re::kVkRight, 'D'), pad.right_value, driver.right,
          driver.right_value);
    driver.fire = (keys != nullptr ? KeyBindings::down(keys->fire, down) : down(re::kVkSpace)) || pad.fire;
    return driver;
}

Image race_frame(sim::RacePicture& picture, const Track& track, const HudFonts& fonts, const sim::RaceSim& sim) {
    const Surface& surface = picture.render();
    Image image(surface.width, surface.height);
    for (std::size_t i = 0; i < image.pixels.size(); ++i) {
        image.pixels[i] = track.palette[surface.pixels[i]] | 0xFF000000u;
    }
    sim::draw_race_texts(image, fonts, sim, picture, true);
    return image;
}

bool drive_race(re::sdl::Window& window, sim::RaceSim& race, sim::RacePicture& picture, const Track& track,
                const HudFonts& fonts, audio::SoundSystem& sound, const std::array<KeyBindings, 2>* keys,
                SdlGamepad* pad, double seconds, ui::InternalMenu* menu, SdlInput* input, Performance* performance,
                const float* zoom) {
    race.sound.enabled = true;
    race.sound.loudness = [&picture](float x, float y, float z) { return picture.loudness(Vec3{x, y, z}); };
    race.sound.announcer_done = [&sound] { return sound.announcer_done(); };

    using Clock = std::chrono::steady_clock;
    const Clock::time_point began = Clock::now();
    Clock::time_point last = began, over_at{};
    std::chrono::nanoseconds owed{0}, drawing{0};
    int pictures = 0;
    bool left = false;
    constexpr auto kStep = sim::Blend::kStep;
    const bool original = zoom == nullptr;
    sim::Blend blend;
    blend.remember(race, picture.scroll);  // for the pictures before the first step
    while (true) {
        if (!window.pump_messages()) {
            left = true;
            break;
        }
        bool paused = false;
        if (menu != nullptr && input != nullptr) {
            WindowInput pressed = input->take(window);
            if (performance != nullptr) performance->take_keys(pressed);
            if (menu->is_open() && pad != nullptr) {
                for (const int vk : pad->menu_keys(window)) pressed.keys.push_back({vk, 0, false, false});
            }
            menu->input(pressed);
            if (menu->has_jump()) {  // the teleporter leaves this race for another
                left = true;
                break;
            }
            paused = menu->is_open();
        }
        sound.set_paused(paused);
        // the Escape that closed the F10 menu does not leave the race, also while it is held down
        if (!paused && keys != nullptr && window.key_down(re::kVkEscape) &&
            !(menu != nullptr && menu->swallows(re::kVkEscape))) {
            left = true;
            break;
        }
        const Clock::time_point now = Clock::now();
        if (seconds > 0 && std::chrono::duration<double>(now - began).count() >= seconds) break;
        if (!paused) owed += now - last;
        last = now;
        if (owed > kStep * 10) owed = kStep * 10;  // after a pause the race does not run to catch up

        steer(window, race, keys, pad);
        bool stepped = false;
        while (!paused && owed >= kStep) {
            blend.remember(race, picture.scroll);
            race.step();
            picture.follow();
            owed -= kStep;
            stepped = true;
            sound.apply(race.sound.take());
        }
        if (keys != nullptr && race.is_over()) {
            if (over_at == Clock::time_point{} || paused) over_at = now;
            if (now - over_at > std::chrono::seconds(2)) break;  // the finish stays on screen for a moment
        }
        // the view follows the window and the zoom, else the camera keeps the car in the middle of the old size
        const RaceView view = window_view(window.width(), window.height(), track.backdrop.width, track.backdrop.height,
                                          original ? 1.0f : *zoom, original);
        const bool resized = view.width != picture.view_width || view.height != picture.view_height;
        if (resized) {
            picture.view_width = view.width;
            picture.view_height = view.height;
            picture.settle();
            blend.remember(race, picture.scroll);
        }
        if (stepped || paused || resized || sim::Blend::shows_between(race, original)) {
            const Clock::time_point drawing_began = Clock::now();
            Image image;
            blend.draw_between(race, picture.scroll, owed, original,
                               [&] { image = race_frame(picture, track, fonts, race); });
            if (paused && window.width() > 0 && window.height() > 0) {
                // the F10 menu is drawn in window pixels, a zoomed view is too small for it
                const int w = static_cast<int>(image.width * view.scale);
                const int h = static_cast<int>(image.height * view.scale);
                const Placement at{view.scale, (window.width() - w) / 2, (window.height() - h) / 2, w, h};
                image = letterbox(image, window.width(), window.height(), at, false);
            }
            if (paused) menu->draw(image);
            if (performance != nullptr) performance->display.frame();
            window.present(image.pixels.data(), image.width, image.height);
            drawing += Clock::now() - drawing_began;
            ++pictures;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    sound.set_paused(false);
    if (pictures > 0) {
        re::log_line("%d pictures in %.1f s, %.2f ms each; player: lap %u, place %u", pictures,
                     std::chrono::duration<double>(Clock::now() - began).count(),
                     std::chrono::duration<double, std::milli>(drawing).count() / pictures,
                     race.vehicles[race.player()].lap, race.vehicles[race.player()].rank);
    }
    return !left || race.is_over();
}

RaceResult SdlRaceRunner::run(const RaceSetup& setup) {
    sim::RaceSim race;
    Track track;
    HudFonts fonts;
    std::string error;
    if (!load_track(game_dir_ + "/Data", setup.track, track, error) || !fonts.load(game_dir_ + "/Data", error) ||
        !race.load(sim::options_for(setup, game_dir_, seed, autopilot_), error)) {
        re::log_line("race %s: %s", setup.track.c_str(), error.c_str());
        return {};
    }
    sim::RacePicture picture(race, track, game_dir_ + "/Data");
    picture.show_map = setup.show_map;
    picture.flip_view = setup.flip_view;
    picture.settle();
    sound_.begin_race(setup.track, race.game_ini.get_int(race.track_name, "MusicID", 0));
    re::log_line("race %s: %zu cars, %d laps", setup.track.c_str(), race.vehicles.size(), race.race.laps);
    window_.set_content_size(picture.view_width, picture.view_height);

    const bool finished = drive_race(window_, race, picture, track, fonts, sound_, keys, pad, 0, menu, &input_,
                                     performance, original ? nullptr : &zoom);
    sound_.end_race(false);
    input_.take(window_);                         // the keys of the race are not for the menus
    if (pad != nullptr) pad->menu_keys(window_);  // nor is a button still held at the finish
    seed = seed * 0x343fdu + 0x269ec3u;

    const RaceResult result = sim::result_of(race, finished);
    for (const RacerResult& r : result.order) {
        const sim::Vehicle& v = race.vehicles[static_cast<std::size_t>(r.entry)];
        re::log_line("race over: %s place %d time %u laps %d", v.view_name.c_str(), v.view_rank, r.time, r.laps_done);
    }
    return result;
}

}  // namespace funk
