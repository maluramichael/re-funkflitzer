#include "race_loop.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

#include "flow/tracks.h"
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

// A key or the left mouse button: Track::OnLoading (0x0041c100) goes on. The pad is an addition.
bool pressed_something(RaceWindow& window, const WindowInput& input) {
    return !input.keys.empty() || input.pressed || input.held || !window.pad_menu_keys().empty();
}

// 0x00409c60: what is pressed ends a demo, moving the mouse does not.
bool ends_demo(RaceWindow& window, const WindowInput& input) {
    return input.right_pressed || input.right_held || pressed_something(window, input);
}

// What leaves or stops the race, once per pass and the same on the loading screen as in the race.
class LoopControls {
public:
    LoopControls(RaceWindow& window, sim::RaceSim& race, const RaceLoopOptions& options)
        : window_(window), race_(race), options_(options), pause_(race) {}

    // false: the race is left, or over if finished().
    bool update() {
        const bool demo = race_.is_demo();
        input_ = take_input(window_, options_, demo);
        if (demo && (race_.is_over() || ends_demo(window_, input_))) return false;
        if (options_.menu != nullptr && options_.menu->has_jump()) return false;  // the teleporter: another race
        if (options_.devices == nullptr || demo) return true;
        // Application::Idle (0x004017e0) feeds the cheats with every key of a race of the menus
        if (!menu_open()) {
            for (const WindowInput::Key& key : input_.keys) race_.type_cheat(key.vk, key.ch);
        }
        const bool pause_down = KeyBindings::down(options_.pause_keys, [this](int vk) { return window_.key_down(vk); });
        const RacePause::Outcome outcome = pause_.update(input_.keys, pause_down, menu_open());
        finished_ = outcome == RacePause::Outcome::Finish;
        return outcome == RacePause::Outcome::GoOn;
    }

    const WindowInput& input() const { return input_; }
    bool menu_open() const { return options_.menu != nullptr && options_.menu->is_open(); }
    bool finished() const { return finished_; }
    const RacePause& pause() const { return pause_; }

private:
    RaceWindow& window_;
    sim::RaceSim& race_;
    const RaceLoopOptions& options_;
    RacePause pause_;
    WindowInput input_;
    bool finished_ = false;
};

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

// The view follows the window and the zoom. A window without a size keeps the view it had.
void fit_view(const RaceWindow& window, const float* zoom, const Track& track, RaceView& view) {
    const int w = window.width(), h = window.height();
    if (w <= 0 || h <= 0) return;
    view =
        window_view(w, h, track.backdrop.width, track.backdrop.height, zoom != nullptr ? *zoom : 1.0f, zoom == nullptr);
}

// The picture gets the size of the view, else the camera keeps the car in the middle of the old one. true: it changed.
bool resize(sim::RacePicture& picture, const RaceView& view) {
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

// The time the clock owes the race, and the blend that draws the pictures between its steps.
struct StepClock {
    std::chrono::steady_clock::duration owed{0};
    sim::Blend blend;
};

// The steps the clock owes, each remembered for the blend first; true when one ran.
bool run_owed_steps(sim::RaceSim& race, sim::RacePicture& picture, StepClock& clock, audio::SoundSystem* sound) {
    bool stepped = false;
    while (clock.owed >= kStep && !race.is_over()) {
        clock.blend.remember(race, picture.scroll);
        race.step();
        picture.follow();
        clock.owed -= kStep;
        stepped = true;
        if (sound != nullptr) sound->apply(race.sound.take());
    }
    return stepped;
}

void log_pictures(const sim::RaceSim& race, int pictures, std::chrono::steady_clock::duration spent,
                  std::chrono::steady_clock::duration drawing) {
    const sim::Vehicle& player = race.vehicles[static_cast<std::size_t>(race.player())];
    re::log_line("%d pictures in %.1f s, %.2f ms each; player: lap %u, place %u", pictures,
                 std::chrono::duration<double>(spent).count(),
                 std::chrono::duration<double, std::milli>(drawing).count() / pictures, player.lap, player.rank);
}

// The loading screen and the zoom into the track. As in the original (Race::Draw, 0x00413b20) a pause or the question
// after Escape does not stop it, the race then begins with it. false: the race is left.
bool run_intro(RaceWindow& window, LoopControls& controls, sim::RaceSim& race, sim::RacePicture& picture,
               const Track& track, const RaceLoopOptions& options) {
    sim::RaceIntro& intro = *options.intro;
    using State = sim::RaceIntro::State;
    window.take_input();  // Race::Start (0x00413800) empties the key queue
    RaceView view{picture.view_width, picture.view_height, 1.0f};
    auto last = options.clock();
    std::chrono::steady_clock::duration owed{0};
    while (window.pump()) {
        if (!controls.update()) return false;
        const bool menu_open = controls.menu_open();
        const auto now = options.clock();
        if (!menu_open) owed += now - last;
        last = now;
        const State before = intro.state();
        const int frames = static_cast<int>(owed / kStep);
        owed %= kStep;
        if (!menu_open) intro.update(frames, pressed_something(window, controls.input()), race.sound);
        if (options.sound != nullptr) {
            options.sound->set_paused(menu_open);
            options.sound->apply(race.sound.take());
        }
        if (intro.state() == State::Done) return true;

        fit_view(window, options.zoom, track, view);
        const bool resized = resize(picture, view);
        const bool draws = options.draw_every_pass || menu_open || resized || frames > 0 || intro.state() != before;
        bool drawn = false;
        if (draws && intro.state() == State::Zoom) {
            const IndexedImage frame =
                intro.draw_zoom(track.backdrop, picture.zoom_target(), picture.view_width, picture.view_height);
            drawn = window.show(frame, track.palette, view, menu_open ? options.menu : nullptr);
        } else if (draws) {
            const RaceView whole =
                window_view(window.width(), window.height(), track.backdrop.width, track.backdrop.height, 1.0f, true);
            drawn = window.show(intro.draw_loading(track.palette, options.fonts), track.palette, whole,
                                menu_open ? options.menu : nullptr);
        }
        window.wait(drawn, menu_open);
    }
    return false;
}

}  // namespace

bool load_intro(const RaceSetup& setup, const sim::RaceSim& race, const std::string& game_dir, sim::RaceIntro& intro) {
    std::string error;
    if (!intro.load(game_dir + "/Data", TrackList::cup_number(setup.track), error)) {
        re::log_line("race %s: no loading screen: %s", setup.track.c_str(), error.c_str());
        return false;
    }
    if (setup.kind == RaceKind::Cup)
        intro.set_cup({setup.track_title, setup.cup_stage, setup.cup_heats, setup.cup_track}, race);
    return true;
}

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
    LoopControls controls(window, race, options);
    if (options.intro != nullptr) {
        if (!run_intro(window, controls, race, picture, track, options)) return controls.finished();
    } else if (options.sound != nullptr) {
        options.sound->start_race_music();
    }
    const bool original = options.zoom == nullptr;
    const Clock::time_point began = options.clock();
    Clock::time_point last = began;
    std::optional<Clock::time_point> over_at;
    Clock::duration drawing{0};
    int pictures = 0;
    RaceView view{picture.view_width, picture.view_height, 1.0f};
    StepClock steps;
    steps.blend.remember(race, picture.scroll);  // for the pictures before the first step
    const RacePause& pause = controls.pause();
    while (window.pump()) {
        if (!controls.update()) break;
        const bool menu_open = controls.menu_open();
        const bool paused = menu_open || pause.paused();
        if (options.sound != nullptr) options.sound->set_paused(paused);
        const Clock::time_point now = options.clock();
        if (options.seconds > 0 && std::chrono::duration<double>(now - began).count() >= options.seconds) break;
        // after a gap the race does not run to catch up
        if (!paused) steps.owed = std::min<Clock::duration>(steps.owed + (now - last), 10 * kStep);
        last = now;

        steer(window, race, options);
        const bool stepped = !paused && run_owed_steps(race, picture, steps, options.sound);
        if (options.devices != nullptr && race.is_over()) {
            if (!over_at || paused) over_at = now;
            if (now - *over_at > kFinishShown) break;
        }

        fit_view(window, options.zoom, track, view);
        const bool resized = resize(picture, view);
        if (resized) steps.blend.remember(race, picture.scroll);
        // After the finish nothing steps any more: every pass draws, so that a closed F10 menu leaves the screen.
        const bool draws = options.draw_every_pass || stepped || paused || resized || race.is_over() ||
                           sim::Blend::shows_between(race, original);
        bool drawn = false;
        if (draws) {
            const Clock::time_point drawing_began = options.clock();
            IndexedImage frame;
            steps.blend.draw_between(race, picture.scroll, steps.owed, original,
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
    if (pictures > 0) log_pictures(race, pictures, options.clock() - began, drawing);
    return controls.finished() || race.is_over();
}

}  // namespace funk
