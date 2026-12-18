#include "sdl_race.h"

#include <chrono>
#include <cstdio>
#include <thread>

#include "re/log.h"
#include "re/vk.h"
#include "sim/race_runner.h"

namespace funk {

namespace {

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
void draw_hud(Image& image, const HudFonts& fonts, const sim::RaceSim& sim, const sim::Vehicle& car) {
    static const int kVehicleColors[4] = {11, 15, 10, 12};  // g_vehicleColors
    const std::uint32_t color = fixed_color(kVehicleColors[car.index & 3]);
    const std::uint32_t white = fixed_color(16);
    const int line_height = fonts.name.height - 2;
    print(image, fonts.name, car.view_name, 5, 5, color);
    if (!car.is_finished()) {
        const int laps = sim.race.laps;
        char text[64];
        if (sim.vehicles.size() == 1) {
            std::snprintf(text, sizeof text, "Runde: %u/%d", car.lap + 1, laps);
        } else {
            std::snprintf(text, sizeof text, "Runde: %u/%d  Pos.: %u/%zu", car.lap + 1, laps, car.rank,
                          sim.vehicles.size());
        }
        print(image, fonts.status, text, 5, 5 + line_height, color);
    }

    const int center = (image.width - text_width(fonts.status, "Time: 00:00")) / 2;
    print(image, fonts.status, clock_text(sim.race_time), center + 7, 5, white);
    const bool blink = (sim.frames >> 4) & 1;
    if (blink && car.lap + 1 == static_cast<unsigned>(sim.race.laps) && !car.is_finished()) {
        print(image, fonts.status, "Letzte Runde", (image.width - text_width(fonts.status, "Letzte Runde")) / 2,
              fonts.status.height + 6, white);
    }

    if (car.is_finished()) {
        print(image, fonts.large, "Ziel! Platz " + std::to_string(car.view_rank), 0, image.height / 4, white);
    }
}

// OnInput: the keys of the human cars, once per frame before the steps, as in the original
void steer(const re::sdl::Window& window, sim::RaceSim& race, const std::array<KeyBindings, 2>* keys) {
    const auto down = [&window](int vk) { return window.key_down(vk); };
    std::size_t human = 0;
    for (sim::Vehicle& car : race.vehicles) {
        if (!car.is_human() || human >= 2) continue;
        const std::size_t seat = human++;
        if (car.control == 2) continue;  // the autopilot drives it
        sim::DriverKeys driver;
        if (keys != nullptr) {
            const KeyBindings& k = (*keys)[seat];
            driver.accelerate = KeyBindings::down(k.accelerate, down);
            driver.brake = KeyBindings::down(k.brake, down);
            driver.left = KeyBindings::down(k.turn_left, down);
            driver.right = KeyBindings::down(k.turn_right, down);
            driver.fire = KeyBindings::down(k.fire, down);
        } else {
            driver.accelerate = down(re::kVkUp) || down('W');
            driver.brake = down(re::kVkDown) || down('S');
            driver.left = down(re::kVkLeft) || down('A');
            driver.right = down(re::kVkRight) || down('D');
            driver.fire = down(re::kVkSpace);
        }
        car.on_input(driver);
    }
}

}  // namespace

Image race_frame(sim::RacePicture& picture, const Track& track, const HudFonts& fonts, const sim::RaceSim& sim) {
    const Surface& surface = picture.render();
    Image image(surface.width, surface.height);
    for (std::size_t i = 0; i < image.pixels.size(); ++i) {
        image.pixels[i] = track.palette[surface.pixels[i]] | 0xFF000000u;
    }
    draw_hud(image, fonts, sim, sim.vehicles[sim.player()]);
    return image;
}

bool drive_race(re::sdl::Window& window, sim::RaceSim& race, sim::RacePicture& picture, const Track& track,
                const HudFonts& fonts, audio::SoundSystem& sound, const std::array<KeyBindings, 2>* keys,
                double seconds) {
    race.sound.enabled = true;
    race.sound.loudness = [&picture](float x, float y, float z) { return picture.loudness(Vec3{x, y, z}); };
    race.sound.announcer_done = [&sound] { return sound.announcer_done(); };

    using Clock = std::chrono::steady_clock;
    const Clock::time_point began = Clock::now();
    Clock::time_point last = began, over_at{};
    std::chrono::nanoseconds owed{0}, drawing{0};
    int pictures = 0;
    bool left = false;
    const std::chrono::milliseconds step_time{16};  // the original runs a logic step every 16 ms
    while (true) {
        if (!window.pump_messages() || (keys != nullptr && window.key_down(re::kVkEscape))) {
            left = true;
            break;
        }
        const Clock::time_point now = Clock::now();
        if (seconds > 0 && std::chrono::duration<double>(now - began).count() >= seconds) break;
        owed += now - last;
        last = now;
        if (owed > step_time * 10) owed = step_time * 10;  // after a pause the race does not run to catch up

        steer(window, race, keys);
        bool stepped = false;
        while (owed >= step_time) {
            race.step();
            picture.follow();
            owed -= step_time;
            stepped = true;
            sound.apply(race.sound.take());
        }
        if (keys != nullptr && race.is_over()) {
            if (over_at == Clock::time_point{}) over_at = now;
            if (now - over_at > std::chrono::seconds(2)) break;  // the finish stays on screen for a moment
        }
        if (stepped) {
            const Clock::time_point drawing_began = Clock::now();
            const Image image = race_frame(picture, track, fonts, race);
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
    picture.settle();
    sound_.begin_race(setup.track, race.game_ini.get_int(race.track_name, "MusicID", 0));
    re::log_line("race %s: %zu cars, %d laps", setup.track.c_str(), race.vehicles.size(), race.race.laps);
    window_.set_content_size(picture.view_width, picture.view_height);

    const bool finished = drive_race(window_, race, picture, track, fonts, sound_, keys, 0);
    sound_.end_race(false);
    input_.take(window_);  // the keys of the race are not for the menus
    seed = seed * 0x343fdu + 0x269ec3u;

    const RaceResult result = sim::result_of(race, finished);
    for (const RacerResult& r : result.order) {
        const sim::Vehicle& v = race.vehicles[static_cast<std::size_t>(r.entry)];
        re::log_line("race over: %s place %d time %u laps %d", v.view_name.c_str(), v.view_rank, r.time, r.laps_done);
    }
    return result;
}

}  // namespace funk
