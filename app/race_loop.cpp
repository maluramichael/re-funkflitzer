#include "race_loop.h"

#include <algorithm>
#include <cstddef>
#include <optional>

#include "re/log.h"
#include "re/vk.h"
#include "sim/blend.h"
#include "sim/driver_input.h"
#include "sim/race_hud.h"

namespace funk {

namespace {

constexpr auto kStep = sim::Blend::kStep;
constexpr std::chrono::seconds kFinishShown{2};

void connect_sound(sim::RaceSim& race, const sim::RacePicture& picture, audio::SoundSystem& sound) {
    race.sound.enabled = true;
    race.sound.loudness = [&picture](float x, float y, float z) { return picture.loudness(Vec3{x, y, z}); };
    race.sound.announcer_done = [&sound] { return sound.announcer_done(); };
}

// The input since the last pass goes to Ctrl+F11 and the F10 menu; driving asks for the held keys instead.
void take_input(RaceWindow& window, const RaceLoopOptions& options) {
    WindowInput input = window.take_input();
    if (options.performance != nullptr) options.performance->take_keys(input);
    if (options.menu == nullptr) return;
    if (options.menu->is_open()) {
        for (const int vk : window.pad_menu_keys()) input.keys.push_back({vk, 0, false, false});
    }
    options.menu->input(input);
}

// The Escape that closed the F10 menu does not leave the race, also while it is held down.
bool escape_leaves(const RaceWindow& window, const RaceLoopOptions& options) {
    return options.keys != nullptr && window.key_down(re::kVkEscape) &&
           !(options.menu != nullptr && options.menu->swallows(re::kVkEscape));
}

// OnInput: the keys and pads of the human cars, once per pass before the steps, as in the original
void steer(RaceWindow& window, sim::RaceSim& race, const std::array<KeyBindings, 2>* keys) {
    const std::vector<int> players = race.players();
    const auto down = [&window](int vk) { return window.key_down(vk); };
    for (std::size_t seat = 0; seat < players.size() && seat < 2; ++seat) {
        sim::Vehicle& car = race.vehicles[static_cast<std::size_t>(players[seat])];
        if (car.control == 2) continue;  // the autopilot drives it
        const PadButtons held = window.pad(static_cast<int>(seat));
        car.on_input(sim::driver_keys(down, keys != nullptr ? &(*keys)[seat] : nullptr, held));
    }
}

// The view follows the window and the zoom, else the camera keeps the car in the middle of the old size. A window
// without a size keeps the view it had. true: the size of the picture changed.
bool fit_view(const RaceWindow& window, const float* zoom, const Track& track, sim::RacePicture& picture,
              RaceView& view) {
    const int w = window.width(), h = window.height();
    if (w <= 0 || h <= 0) return false;
    view =
        window_view(w, h, track.backdrop.width, track.backdrop.height, zoom != nullptr ? *zoom : 1.0f, zoom == nullptr);
    if (view.width == picture.view_width && view.height == picture.view_height) return false;
    picture.view_width = view.width;
    picture.view_height = view.height;
    picture.settle();
    return true;
}

IndexedImage draw_frame(sim::RacePicture& picture, const Track& track, const sim::RaceSim& race,
                        const RaceLoopOptions& options) {
    IndexedImage frame;
    frame.width = picture.view_width;
    frame.height = picture.view_height;
    frame.pixels = picture.render().pixels;
    if (options.fonts != nullptr)
        sim::draw_race_texts(frame.pixels, track.palette, *options.fonts, race, picture, options.names);
    return frame;
}

}  // namespace

bool run_race_loop(RaceWindow& window, sim::RaceSim& race, sim::RacePicture& picture, const Track& track,
                   const RaceLoopOptions& options) {
    using Clock = std::chrono::steady_clock;
    if (options.sound != nullptr) connect_sound(race, picture, *options.sound);
    const bool original = options.zoom == nullptr;
    const Clock::time_point began = options.clock();
    Clock::time_point last = began;
    std::optional<Clock::time_point> over_at;
    Clock::duration owed{0}, drawing{0};
    int pictures = 0;
    RaceView view{picture.view_width, picture.view_height, 1.0f};
    sim::Blend blend;
    blend.remember(race, picture.scroll);  // for the pictures before the first step
    while (window.pump()) {
        take_input(window, options);
        if (options.menu != nullptr && options.menu->has_jump()) break;  // the teleporter leaves for another race
        const bool paused = options.menu != nullptr && options.menu->is_open();
        if (options.sound != nullptr) options.sound->set_paused(paused);
        if (!paused && escape_leaves(window, options)) break;
        const Clock::time_point now = options.clock();
        if (options.seconds > 0 && std::chrono::duration<double>(now - began).count() >= options.seconds) break;
        // after a gap the race does not run to catch up
        if (!paused) owed = std::min<Clock::duration>(owed + (now - last), 10 * kStep);
        last = now;

        steer(window, race, options.keys);
        bool stepped = false;
        while (!paused && owed >= kStep && !race.is_over()) {
            blend.remember(race, picture.scroll);
            race.step();
            picture.follow();
            owed -= kStep;
            stepped = true;
            if (options.sound != nullptr) options.sound->apply(race.sound.take());
        }
        if (options.keys != nullptr && race.is_over()) {
            if (!over_at || paused) over_at = now;
            if (now - *over_at > kFinishShown) break;
        }

        const bool resized = fit_view(window, options.zoom, track, picture, view);
        if (resized) blend.remember(race, picture.scroll);
        // After the finish nothing steps any more: every pass draws, so that a closed F10 menu leaves the screen.
        const bool draws = options.draw_every_pass || stepped || paused || resized || race.is_over() ||
                           sim::Blend::shows_between(race, original);
        bool drawn = false;
        if (draws) {
            const Clock::time_point drawing_began = options.clock();
            IndexedImage frame;
            blend.draw_between(race, picture.scroll, owed, original,
                               [&] { frame = draw_frame(picture, track, race, options); });
            drawn = window.show(frame, track.palette, view, paused ? options.menu : nullptr);
            drawing += options.clock() - drawing_began;
            ++pictures;
        }
        window.wait(drawn, paused);
    }
    if (options.sound != nullptr) options.sound->set_paused(false);
    if (pictures > 0) {
        const sim::Vehicle& player = race.vehicles[static_cast<std::size_t>(race.player())];
        re::log_line("%d pictures in %.1f s, %.2f ms each; player: lap %u, place %u", pictures,
                     std::chrono::duration<double>(options.clock() - began).count(),
                     std::chrono::duration<double, std::milli>(drawing).count() / pictures, player.lap, player.rank);
    }
    return race.is_over();
}

}  // namespace funk
