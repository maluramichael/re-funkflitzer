#include "race_loop.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

#include "re/log.h"
#include "re/vk.h"
#include "sim/blend.h"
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

// Race::Update (0x004139a0): the pause key stops the race and lets it go on, Escape stops it and asks.
class RacePause {
public:
    enum class Outcome { GoOn, Leave, Finish };

    explicit RacePause(const sim::RaceSim& race) : race_(race) {}

    // Once per pass with the keys pressed since the last one. `pause_down`: the pause key is held, it acts when it goes
    // down. `menu_open`: the F10 menu has the keyboard.
    Outcome update(const std::vector<WindowInput::Key>& pressed, bool pause_down, bool menu_open) {
        for (const WindowInput::Key& key : pressed) {
            const Outcome outcome = press(key.vk);
            if (outcome != Outcome::GoOn) return outcome;
        }
        if (pause_down && !pause_was_down_ && !menu_open) {
            paused_ = !paused_;
            quit_asked_ = false;
        }
        pause_was_down_ = pause_down;
        return Outcome::GoOn;
    }

    bool paused() const { return paused_; }
    // What Race::Draw (0x00413b20) writes over the race that stands still; mode 1 is a cup.
    const char* notice() const {
        if (!quit_asked_) return "Angehalten";
        return race_.race.mode == 1 ? "Strecke verlassen? (J/N)" : "Rennen verlassen? (J/N)";
    }

private:
    // A held Escape repeats and counts again, as in the original.
    Outcome press(int vk) {
        if (!paused_) {
            if (vk != re::kVkEscape) return Outcome::GoOn;
            // Vehicles::AllStopped (0x00423010)
            if (std::all_of(race_.vehicles.begin(), race_.vehicles.end(),
                            [](const sim::Vehicle& v) { return v.is_finished(); }))
                return Outcome::Finish;
            paused_ = quit_asked_ = true;
        } else if (quit_asked_) {
            if (vk == 'J') return Outcome::Leave;
            if (vk == 'N' || vk == re::kVkEscape) paused_ = false;
        }
        return Outcome::GoOn;
    }

    const sim::RaceSim& race_;
    bool paused_ = false;          // Race::m_paused
    bool quit_asked_ = false;      // g_quitAsked
    bool pause_was_down_ = false;  // Control::m_down
};

// The input since the last pass goes to Ctrl+F11 and the F10 menu, what they leave is returned; driving asks for the
// held keys instead.
WindowInput take_input(RaceWindow& window, const RaceLoopOptions& options, bool demo) {
    WindowInput input = window.take_input();
    if (options.devices != nullptr) options.devices->take(input);
    if (options.performance != nullptr) options.performance->take_keys(input);
    if (options.menu == nullptr || demo) return input;
    if (options.menu->is_open()) {
        for (const int vk : window.pad_menu_keys()) input.keys.push_back({vk, 0, false, false});
    }
    options.menu->input(input);
    return input;
}

// 0x00409c60: what is pressed ends a demo, moving the mouse does not. The pad is an addition.
bool ends_demo(RaceWindow& window, const WindowInput& input) {
    return !input.keys.empty() || input.pressed || input.held || input.right_pressed || input.right_held ||
           !window.pad_menu_keys().empty();
}

// OnInput: the devices, joysticks and pads of the human cars, once per pass before the steps, as in the original
void steer(RaceWindow& window, sim::RaceSim& race, const RaceLoopOptions& options) {
    const std::vector<int> players = race.players();
    const sim::PlayerDevices none;
    sim::DeviceInput devices =
        (options.devices != nullptr ? *options.devices : none).state([&window](int vk) { return window.key_down(vk); });
    for (std::size_t seat = 0; seat < players.size() && seat < 2; ++seat) {
        sim::Vehicle& car = race.vehicles[static_cast<std::size_t>(players[seat])];
        if (car.control == 2) continue;  // the autopilot drives it
        const ControlBindings* bindings = options.devices != nullptr ? &options.devices->bindings[seat] : nullptr;
        devices.pad = window.pad(static_cast<int>(seat));
        devices.joystick = bindings != nullptr && bindings->device >= kFirstJoystick
                               ? window.joystick(bindings->device - kFirstJoystick)
                               : JoystickState{};
        car.on_input(sim::driver_keys(devices, bindings));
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

void connect_devices(Session& session, const sim::PlayerDevices& devices, std::function<bool(int)> key_down,
                     std::function<JoystickState(int)> joystick) {
    session.key_down = std::move(key_down);
    session.joystick = std::move(joystick);
    session.control_value = [&session, &devices](std::size_t player, DriveControl control) {
        const ControlBindings& bindings = session.bindings[player];
        sim::DeviceInput input = devices.state(session.key_down);
        input.tuning = session.prefs.tuning;  // the tuning page shows what it sets before anything is saved
        if (bindings.device >= kFirstJoystick && session.joystick)
            input.joystick = session.joystick(bindings.device - kFirstJoystick);
        return sim::control_value(input, bindings, control);
    };
}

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
    RacePause pause(race);
    bool finished = false;
    const bool demo = race.is_demo();
    while (window.pump()) {
        const WindowInput input = take_input(window, options, demo);
        if (demo && (race.is_over() || ends_demo(window, input))) break;
        if (options.menu != nullptr && options.menu->has_jump()) break;  // the teleporter leaves for another race
        const bool menu_open = options.menu != nullptr && options.menu->is_open();
        if (options.devices != nullptr && !demo) {
            const bool pause_down =
                KeyBindings::down(options.pause_keys, [&window](int vk) { return window.key_down(vk); });
            const RacePause::Outcome outcome = pause.update(input.keys, pause_down, menu_open);
            finished = outcome == RacePause::Outcome::Finish;
            if (outcome != RacePause::Outcome::GoOn) break;
        }
        const bool paused = menu_open || pause.paused();
        if (options.sound != nullptr) options.sound->set_paused(paused);
        const Clock::time_point now = options.clock();
        if (options.seconds > 0 && std::chrono::duration<double>(now - began).count() >= options.seconds) break;
        // after a gap the race does not run to catch up
        if (!paused) owed = std::min<Clock::duration>(owed + (now - last), 10 * kStep);
        last = now;

        steer(window, race, options);
        bool stepped = false;
        while (!paused && owed >= kStep && !race.is_over()) {
            blend.remember(race, picture.scroll);
            race.step();
            picture.follow();
            owed -= kStep;
            stepped = true;
            if (options.sound != nullptr) options.sound->apply(race.sound.take());
        }
        if (options.devices != nullptr && race.is_over()) {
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
            if (pause.paused() && options.fonts != nullptr)
                sim::draw_race_notice(frame, track.palette, *options.fonts, pause.notice());
            drawn = window.show(frame, track.palette, view, menu_open ? options.menu : nullptr);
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
    return finished || race.is_over();
}

}  // namespace funk
