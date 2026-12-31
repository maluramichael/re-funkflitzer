// The race loop of the programs (app/race_loop.h) in a window that does not exist, on a clock that only the window
// moves.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "race_loop.h"
#include "re/test.h"
#include "re/vk.h"
#include "sim/race_hud.h"

using re::test::check;
using std::chrono::milliseconds;

namespace {

using Time = std::chrono::steady_clock::time_point;

class FakeWindow : public funk::RaceWindow {
public:
    // Called at the start of every pass, before the loop asks for anything. false closes the window.
    std::function<bool()> on_pass;
    std::function<void()> on_wait;
    milliseconds pass_time{4};
    Time now{};
    std::set<int> held;
    int client_width = 800, client_height = 600;

    int passes = 0, pictures = 0;
    funk::IndexedImage last;
    bool last_had_menu = false;

    milliseconds elapsed() const { return std::chrono::duration_cast<milliseconds>(now - Time{}); }
    void press(int vk) { input_.keys.push_back({vk, 0, false, false}); }
    void type(const std::string& text) {
        for (const char c : text) {
            funk::WindowInput::Key key;
            key.ch = static_cast<unsigned char>(c);
            input_.keys.push_back(key);
        }
    }
    void move_joystick(std::size_t index, float x, float y) { joysticks_.at(index).axis = {x, y}; }
    void brake_with_the_pad() { pad_.brake_value = 1.0f; }
    void click() { input_.pressed = true; }
    void right_click() { input_.right_pressed = true; }
    void press_on_the_pad(int vk) { pad_keys_.push_back(vk); }
    void move_mouse(int dx, int dy) {
        input_.mouse_dx += dx;
        input_.mouse_dy += dy;
    }

    bool pump() override {
        ++passes;
        return on_pass();
    }
    funk::WindowInput take_input() override { return std::exchange(input_, {}); }
    bool key_down(int vk) const override { return held.count(vk) != 0; }
    int width() const override { return client_width; }
    int height() const override { return client_height; }
    funk::PadButtons pad(int seat) override { return seat == 0 ? pad_ : funk::PadButtons{}; }
    funk::JoystickState joystick(int index) override { return joysticks_.at(static_cast<std::size_t>(index)); }
    std::vector<int> pad_menu_keys() override { return std::exchange(pad_keys_, {}); }
    bool show(const funk::IndexedImage& frame, const funk::Palette&, const funk::RaceView&,
              funk::ui::InternalMenu* open_menu) override {
        ++pictures;
        last = frame;
        last_had_menu = open_menu != nullptr;
        return true;
    }
    void wait(bool, bool) override {
        now += pass_time;
        if (on_wait) on_wait();
    }

private:
    funk::WindowInput input_;
    std::array<funk::JoystickState, 4> joysticks_;
    funk::PadButtons pad_;
    std::vector<int> pad_keys_;
};

funk::ui::InternalHost default_settings() {
    funk::ui::InternalHost host;
    host.settings = [] { return funk::Settings{}; };
    host.apply = [](const funk::Settings&) {};
    return host;
}

// Player 1 on frogpond for one lap, the computer driver steers. The picture is 800 x 600 like the window.
struct Race {
    funk::sim::RaceSim sim;
    funk::Track track;
    funk::HudFonts fonts;
    funk::sim::RacePicture picture;
    FakeWindow window;
    funk::Session session;
    funk::sim::PlayerDevices devices;
    funk::ui::InternalMenu menu;
    funk::RaceLoopOptions options;
    funk::sim::RaceIntro intro;
    float zoom = 1.0f;
    std::vector<std::pair<long long, int>> presses;  // press_at

    explicit Race(const std::string& game_dir, int cars = 1, int mode = 0)
        : picture(loaded(game_dir, cars, mode), track, game_dir + "/Data"),
          session(game_dir, ""),
          devices{session.bindings, {}, false, false, {}},
          menu(game_dir, session, default_settings(), true) {
        picture.settle();
        session.key_down = [this](int vk) { return window.key_down(vk); };
        options.devices = &devices;
        options.menu = &menu;
        options.zoom = &zoom;
        options.fonts = &fonts;
        options.clock = [this] { return window.now; };
    }

    // As a race of the menus: the loading screen comes first.
    void with_intro(const funk::RaceSetup& setup) {
        check(funk::load_intro(setup, sim, session.game_dir, intro), "the loading screen of " + setup.track);
        options.intro = &intro;
    }
    bool run() { return funk::run_race_loop(window, sim, picture, track, options); }
    void close_after(milliseconds time) {
        window.on_pass = [this, time] { return window.elapsed() < time; };
    }
    // Runs for `length` ms with the keys of press_at; `each` is called at the start of every pass.
    void play(long long length, std::function<void(long long)> each = nullptr) {
        window.on_pass = [this, length, each = std::move(each)] {
            const long long ms = window.elapsed().count();
            for (const auto& [at, vk] : presses)
                if (at == ms) window.press(vk);
            if (each) each(ms);
            return ms < length;
        };
    }
    void press_at(long long ms, int vk) { presses.emplace_back(ms, vk); }
    // The picture of now with the box in the middle.
    std::vector<std::uint8_t> with_notice(const std::string& text) {
        funk::IndexedImage frame;
        frame.width = picture.view_width;
        frame.height = picture.view_height;
        frame.pixels = picture.render().pixels;
        funk::sim::draw_race_texts(frame.pixels, track.palette, fonts, sim, picture, options.names);
        funk::sim::draw_race_notice(frame, track.palette, fonts, text);
        return frame.pixels;
    }
    // Without pictures up to the step after which the race is over.
    void drive_to_the_finish() {
        constexpr int kLimit = 20000;  // a lap takes about 2000 steps
        for (int step = 0; step < kLimit && !sim.is_over(); ++step) sim.step();
        check(sim.is_over(), "the computer driver finishes the lap");
    }

private:
    const funk::sim::RaceSim& loaded(const std::string& game_dir, int cars, int mode) {
        funk::sim::SimOptions with;
        with.game_dir = game_dir;
        with.vehicle_count = cars;
        with.mode = mode;
        with.human = with.autopilot = mode != funk::sim::kDemoMode;
        with.laps = 1;
        std::string error;
        check(sim.load(with, error), "race: " + error);
        check(funk::load_track(game_dir + "/Data", with.track, track, error), "track: " + error);
        check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
        return sim;
    }
};

funk::RaceSetup menu_race() {
    funk::RaceSetup setup;
    setup.track = "FROGPOND";
    return setup;
}

constexpr bool kNothing = false, kKey = true;  // RaceIntro::update, pressed
constexpr const char* kQualifying = "QUALIFIZIERUNG";

funk::RaceSetup cup_race(int track, const std::string& stage) {
    funk::RaceSetup setup = menu_race();
    setup.kind = funk::RaceKind::Cup;
    setup.track_title = "Froschteich";
    setup.cup_stage = stage;
    setup.cup_heats = stage != kQualifying;
    setup.cup_track = track;
    return setup;
}

// "start 3053 loop, stop 3053"
std::string names_of(const funk::audio::SoundCommands& commands) {
    using Kind = funk::audio::SoundCommand::Kind;
    std::string out;
    for (const funk::audio::SoundCommand& c : commands) {
        const char* const kind = c.kind == Kind::start        ? "start"
                                 : c.kind == Kind::stop       ? "stop"
                                 : c.kind == Kind::music      ? "music"
                                 : c.kind == Kind::race_music ? "race music"
                                                              : "other";
        out += (out.empty() ? "" : ", ") + std::string(kind) + " " + std::to_string(c.sound) + (c.loop ? " loop" : "");
    }
    return out;
}

std::string text(unsigned value) {
    return std::to_string(value);
}

}  // namespace

RE_TEST_DATA(race_loop_steps_every_16_ms) {
    struct Case {
        const char* name;
        bool original, every_pass;
        int pictures;
    };
    // 250 passes of 4 ms with 62 steps in them
    for (const Case& c : {Case{"original mode", true, false, 62}, Case{"original mode, every pass", true, true, 250},
                          Case{"pictures between the steps", false, false, 250}}) {
        Race race(game_dir);
        if (c.original) race.options.zoom = nullptr;
        race.options.draw_every_pass = c.every_pass;
        race.close_after(milliseconds(1000));
        const unsigned before = race.sim.frames;
        const std::string name = c.name;
        check(!race.run(), name + ": a closed window is no finish");
        check(race.sim.frames - before == 62, name + ": steps " + text(race.sim.frames - before));
        check(race.window.pictures == c.pictures, name + ": pictures " + std::to_string(race.window.pictures));
    }
}

// A game froze after weeks of uptime (report kind "long uptime"): the clock of the loop starts 60 days after the start
// of the system, past the 49.7 days of a counter of 32 bit, and the race steps as at zero.
RE_TEST_DATA(report_long_uptime_race_loop) {
    for (const long long hours : {0LL, 28LL * 24, 60LL * 24}) {
        Race race(game_dir);
        const Time base = Time{} + std::chrono::hours(hours);
        race.window.now = base;
        race.window.on_pass = [&] { return race.window.now - base < milliseconds(1000); };
        race.options.zoom = nullptr;
        const unsigned before = race.sim.frames;
        race.run();
        check(race.sim.frames - before == 62,
              "after " + std::to_string(hours / 24) + " days: steps " + text(race.sim.frames - before));
    }
}

RE_TEST_DATA(race_loop_runs_at_most_10_steps_after_a_gap) {
    Race race(game_dir);
    race.window.pass_time = milliseconds(500);
    std::vector<unsigned> frames;
    race.window.on_pass = [&] {
        frames.push_back(race.sim.frames);
        return frames.size() < 4;
    };
    race.run();
    check(frames[1] == frames[0], "no step before time has passed");
    check(frames[2] - frames[1] == 10 && frames[3] - frames[2] == 10,
          "steps " + text(frames[2] - frames[1]) + ", " + text(frames[3] - frames[2]));
}

// The race and its sound stand still under the F10 menu, and the Escape that closes it does not leave the race.
RE_TEST_DATA(race_loop_stands_still_under_the_f10_menu) {
    Race race(game_dir);
    funk::audio::SoundSystem sound(game_dir, {100, 100, 100, 0});
    sound.begin_race("FROGPOND", 0);
    race.options.sound = &sound;

    struct Phase {
        unsigned steps = 0;
        int peak = 0;
        bool menu_shown = false;
    };
    std::array<Phase, 3> phases;  // before, under and after the menu, a second each
    const auto phase = [&]() -> Phase& {
        return phases[static_cast<std::size_t>(std::min<long long>(race.window.elapsed() / milliseconds(1000), 2))];
    };
    unsigned frames = race.sim.frames;
    race.window.on_pass = [&] {
        const milliseconds now = race.window.elapsed();
        race.window.held.clear();
        if (now == milliseconds(1000)) race.window.press(re::kVkF10);
        if (now == milliseconds(2000)) race.window.press(re::kVkEscape);
        if (now >= milliseconds(2000) && now < milliseconds(2100)) race.window.held.insert(re::kVkEscape);
        return now < milliseconds(3000);
    };
    race.window.on_wait = [&] {
        race.window.now -= race.window.pass_time;  // still the pass that ends here
        Phase& current = phase();
        race.window.now += race.window.pass_time;
        current.steps += race.sim.frames - std::exchange(frames, race.sim.frames);
        current.menu_shown = current.menu_shown || race.window.last_had_menu;
        std::array<std::int16_t, 256> mixed{};
        sound.mix(mixed.data(), mixed.size() / 2);
        for (const std::int16_t sample : mixed) current.peak = std::max(current.peak, std::abs(int{sample}));
    };
    race.run();

    const auto& [before, under, after] = phases;
    check(before.steps == 62 && under.steps == 0, "steps " + text(before.steps) + ", " + text(under.steps));
    check(after.steps >= 62 && after.steps <= 63, "steps after the menu " + text(after.steps));
    check(!before.menu_shown && under.menu_shown && !after.menu_shown, "the menu is drawn while it is open");
    check(
        before.peak > 0 && under.peak == 0 && after.peak > 0,
        "sound " + std::to_string(before.peak) + ", " + std::to_string(under.peak) + ", " + std::to_string(after.peak));
}

RE_TEST_DATA(race_loop_escape_asks_before_leaving) {
    for (const int mode : {0, 1, 2}) {
        for (const int answer : std::array<int, 3>{'J', 'N', re::kVkEscape}) {
            const std::string name = "mode " + std::to_string(mode) + ", answer " + std::to_string(answer);
            Race race(game_dir);
            race.options.zoom = nullptr;  // else the pictures lie between two steps
            race.sim.race.mode = mode;
            race.press_at(200, re::kVkEscape);
            race.press_at(600, answer);
            unsigned asked = 0, answered = 0;
            bool question = false;
            race.play(1000, [&](long long ms) {
                if (ms == 300) asked = race.sim.frames;
                if (ms != 600) return;
                answered = race.sim.frames;
                question = race.window.last.pixels ==
                           race.with_notice(mode == 1 ? "Strecke verlassen? (J/N)" : "Rennen verlassen? (J/N)");
            });
            check(!race.run(), name + ": no finish");
            check(asked > 0 && asked == answered, name + ": the race stands still under the question");
            check(question, name + ": the question is in the picture");
            const bool left = answer == 'J';
            check(race.window.elapsed() == milliseconds(left ? 600 : 1000), name + ": left or not");
            check((race.sim.frames > answered) != left, name + ": goes on or not");
        }
    }
}

RE_TEST_DATA(race_loop_pause_key_stops_the_race) {
    Race race(game_dir);
    race.options.zoom = nullptr;
    race.options.pause_keys = funk::load_pause_keys(game_dir);
    race.press_at(400, re::kVkEscape);  // asks nothing in a pause
    race.press_at(500, 'J');            // and so there is nothing to answer
    unsigned paused = 0, released = 0;
    bool notice = false;
    race.play(1200, [&](long long ms) {
        race.window.held.clear();
        // held for a while it acts once
        if ((ms >= 200 && ms < 300) || (ms >= 800 && ms < 900)) race.window.held.insert('P');
        if (ms == 300) paused = race.sim.frames;
        if (ms != 800) return;
        released = race.sim.frames;
        notice = race.window.last.pixels == race.with_notice("Angehalten");
    });
    check(!race.run() && race.window.elapsed() == milliseconds(1200), "the race is not left");
    check(paused > 0 && paused == released, "the race stands still");
    check(notice, "the notice is in the picture");
    check(race.sim.frames > released, "the second press lets it go on");
}

// Race::Update clears g_quitAsked with every press of the pause key.
RE_TEST_DATA(race_loop_pause_key_takes_the_question_back) {
    Race race(game_dir);
    race.press_at(200, re::kVkEscape);
    race.press_at(600, 'J');
    unsigned asked = 0;
    race.play(1000, [&](long long ms) {
        race.window.held.clear();
        if (ms == 400) race.window.held.insert('P');
        if (ms == 400) asked = race.sim.frames;
    });
    check(!race.run() && race.window.elapsed() == milliseconds(1000), "J answers nothing any more");
    check(race.sim.frames > asked, "the race goes on");
}

RE_TEST_DATA(race_loop_pause_belongs_to_the_f10_menu_while_it_is_open) {
    Race race(game_dir);
    race.press_at(200, re::kVkF10);
    race.press_at(600, re::kVkEscape);
    unsigned closed = 0;
    race.play(1000, [&](long long ms) {
        race.window.held.clear();
        if (ms >= 300 && ms < 700) race.window.held.insert('P');
        if (ms == 600) closed = race.sim.frames;
    });
    check(!race.run(), "no finish");
    check(race.sim.frames > closed, "neither P nor Escape of the menu stops the race");
}

RE_TEST_DATA(race_loop_pause_is_silent) {
    Race race(game_dir);
    funk::audio::SoundSystem sound(game_dir, {100, 100, 100, 0});
    sound.begin_race("FROGPOND", 0);
    race.options.sound = &sound;
    race.press_at(1000, re::kVkEscape);
    std::array<int, 2> peaks{};  // before and under the question
    race.window.on_wait = [&] {
        std::array<std::int16_t, 256> mixed{};
        sound.mix(mixed.data(), mixed.size() / 2);
        int& peak = peaks[race.window.elapsed() > milliseconds(1000) ? 1 : 0];
        for (const std::int16_t sample : mixed) peak = std::max(peak, std::abs(int{sample}));
    };
    race.play(2000);
    race.run();
    check(peaks[0] > 0 && peaks[1] == 0, "sound " + std::to_string(peaks[0]) + ", " + std::to_string(peaks[1]));
}

RE_TEST_DATA(race_loop_escape_does_nothing_in_a_race_of_track) {
    Race race(game_dir);
    race.options.devices = nullptr;
    race.window.held.insert('P');
    race.press_at(0, re::kVkEscape);
    race.play(100);
    check(!race.run(), "no finish");
    check(race.window.elapsed() == milliseconds(100) && race.sim.frames > 1, "it runs until the window is closed");
}

// The cheats take what is typed in a race of the menus, not under the F10 menu and not in a race of -track.
RE_TEST_DATA(cheats_typed_in_the_race_loop) {
    for (const bool menus : {true, false}) {
        Race race(game_dir);
        if (!menus) race.options.devices = nullptr;
        race.play(100, [&](long long ms) {
            if (ms == 20) race.window.type("moon");
        });
        race.run();
        check(race.sim.cheats.moon == menus, "MOON in a race of the menus only");
        check((race.sim.message == "MOON aktiviert") == menus, race.sim.message);
    }
    Race race(game_dir);
    race.press_at(20, re::kVkF10);
    race.play(100, [&](long long ms) {
        if (ms == 40) race.window.type("moon");
    });
    race.run();
    check(!race.sim.cheats.moon, "the F10 menu has the keyboard");
}

// All cars have stopped, the end delay still runs.
RE_TEST_DATA(race_loop_escape_after_the_last_car_ends_with_the_result) {
    Race race(game_dir);
    constexpr int kLimit = 20000;
    for (int step = 0; step < kLimit && !race.sim.vehicles[0].is_finished(); ++step) race.sim.step();
    check(race.sim.vehicles[0].is_finished() && !race.sim.is_over(), "the end delay runs");
    race.press_at(0, re::kVkEscape);
    race.play(100);
    check(race.run(), "the result counts");
    check(race.window.passes == 1, "at once");
}

RE_TEST_DATA(race_loop_shows_the_finish_for_two_seconds) {
    Race race(game_dir);
    race.drive_to_the_finish();
    const unsigned frames = race.sim.frames;
    race.close_after(milliseconds(10000));
    check(race.run(), "the race reached the finish");
    check(race.window.elapsed() == milliseconds(2004),
          "after " + std::to_string(race.window.elapsed().count()) + " ms");
    check(race.sim.frames == frames, "no step after the end");

    race.window.now = {};
    race.options.devices = nullptr;
    check(race.run(), "-track: closed after the finish");
    check(race.window.elapsed() == milliseconds(10000), "-track: stays until the window is closed");
}

RE_TEST_DATA(race_loop_leaving_after_the_finish_keeps_the_result) {
    Race race(game_dir);
    race.drive_to_the_finish();
    race.window.on_pass = [&] {
        if (race.window.elapsed() == milliseconds(500)) race.window.press(re::kVkEscape);
        return true;
    };
    check(race.run(), "Escape: the result counts");
    check(race.window.elapsed() == milliseconds(500), "and the race ends at once");
}

// Nothing steps after the finish, the F10 menu has to leave the picture all the same.
RE_TEST_DATA(race_loop_closes_the_f10_menu_after_the_finish) {
    for (const bool original : {false, true}) {
        Race race(game_dir);
        if (original) race.options.zoom = nullptr;
        race.drive_to_the_finish();
        bool shown = false;
        race.window.on_pass = [&] {
            const milliseconds now = race.window.elapsed();
            if (now == milliseconds(1000) || now == milliseconds(5000)) race.window.press(re::kVkF10);
            shown = shown || race.window.last_had_menu;
            return now < milliseconds(20000);
        };
        check(race.run(), "the race reached the finish");
        check(shown && !race.window.last_had_menu, "the menu came and went");
        const long long ms = race.window.elapsed().count();
        check(ms > 6900 && ms < 7100, "two seconds after the menu closed: " + std::to_string(ms) + " ms");
    }
}

RE_TEST_DATA(race_loop_follows_the_names_option) {
    std::array<std::vector<std::uint8_t>, 2> shown;
    for (const bool names : {false, true}) {
        Race race(game_dir, 4);
        race.options.names = names;
        race.options.zoom = nullptr;
        race.close_after(milliseconds(800));
        race.run();
        const std::vector<std::uint8_t>& last = race.window.last.pixels;
        std::vector<std::uint8_t> expected = race.picture.render().pixels;
        check(last != expected, "the status text is there");
        funk::sim::draw_race_texts(expected, race.track.palette, race.fonts, race.sim, race.picture, names);
        check(last == expected, names ? "with names" : "the other texts, no names");
        shown[names ? 1 : 0] = last;
    }
    check(shown[0] != shown[1], "the names change the picture");
}

RE_TEST_DATA(race_loop_view_follows_the_window_and_the_zoom) {
    Race race(game_dir);
    std::vector<std::pair<int, int>> sizes;
    race.window.on_pass = [&] {
        if (race.window.passes > 1) sizes.emplace_back(race.window.last.width, race.window.last.height);
        if (race.window.passes == 2) race.window.client_width = 1200;
        if (race.window.passes == 3) race.zoom = 2.0f;
        if (race.window.passes == 4) race.window.client_width = race.window.client_height = 0;
        return race.window.passes < 5;
    };
    race.run();
    const std::vector<std::pair<int, int>> expected = {{800, 600}, {1200, 600}, {600, 300}, {600, 300}};
    check(sizes == expected, "the last one is a window without a size");
}

// The stick is moved in every pass, also in a pause, and keeps its deflection for the next race.
RE_TEST_DATA(race_loop_joystick_drives_the_player_who_chose_it) {
    for (const int device : {0, 2, 3}) {
        Race race(game_dir);
        race.sim.vehicles[0].control = 0;
        race.devices.bindings[0] = funk::default_control_bindings(1);
        race.devices.bindings[0].device = device;
        race.devices.bindings[0].words[3] = race.devices.bindings[0].words[2];
        race.window.move_joystick(0, -1.0f, -1.0f);
        race.window.move_joystick(1, 1.0f, -1.0f);
        race.window.brake_with_the_pad();
        race.play(100);
        race.run();
        const funk::sim::Vehicle& car = race.sim.vehicles[0];
        const std::string name = "device " + std::to_string(device);
        const float throttle = device == 0 ? -1.0f : 1.0f;
        const float wheel = device == 0 ? 0.0f : device == 2 ? -1.0f : 1.0f;
        check(car.throttle == throttle, name + ": throttle " + std::to_string(car.throttle));
        check(car.wheel == wheel, name + ": wheel " + std::to_string(car.wheel));
    }
}

RE_TEST_DATA(race_loop_mouse_drives_the_player_who_chose_it) {
    funk::sim::MouseStick stick;
    {
        Race race(game_dir, 2);
        race.sim.vehicles[0].control = 0;  // the player instead of the computer driver
        race.devices.bindings[0].device = 1;
        race.devices.mouse = stick;
        race.press_at(400, re::kVkEscape);
        float throttle = 0, wheel = 0;
        race.play(800, [&](long long ms) {
            if (ms == 100) race.window.move_mouse(-300, -100);
            if (ms == 400) throttle = race.sim.vehicles[0].throttle, wheel = race.sim.vehicles[0].wheel;
            if (ms == 600) race.window.move_mouse(100, 0);
        });
        race.run();
        stick = race.devices.mouse;
        check(throttle == 1.0f && wheel == -1.0f, "up and left: full throttle, full left");
        check(std::abs(stick.x) < 1e-6f && stick.y == -1.0f, "moved in the pause too");
    }
    for (const int device : {0, 1}) {
        Race race(game_dir);
        race.sim.vehicles[0].control = 0;
        race.devices.bindings[0].device = device;
        race.devices.mouse = stick;
        race.play(100);
        race.run();
        check(race.sim.vehicles[0].throttle == (device == 1 ? 1.0f : 0.0f),
              device == 1 ? "a race begins with the deflection" : "the keyboard is the device, the mouse does nothing");
    }
}

RE_TEST_DATA(demo_race_loop_ends_with_any_key_or_button) {
    struct Case {
        const char* name;
        std::function<void(FakeWindow&)> input;
        bool ends;
    };
    for (const Case& c : {Case{"Space", [](FakeWindow& w) { w.press(re::kVkSpace); }, true},
                          Case{"Escape", [](FakeWindow& w) { w.press(re::kVkEscape); }, true},
                          Case{"F10", [](FakeWindow& w) { w.press(re::kVkF10); }, true},
                          Case{"the pause key", [](FakeWindow& w) { w.press('P'); }, true},
                          Case{"the left button", [](FakeWindow& w) { w.click(); }, true},
                          Case{"the right button", [](FakeWindow& w) { w.right_click(); }, true},
                          Case{"the pad", [](FakeWindow& w) { w.press_on_the_pad(re::kVkReturn); }, true},
                          Case{"moving the mouse", [](FakeWindow& w) { w.move_mouse(50, 20); }, false}}) {
        const std::string name = c.name;
        Race race(game_dir, 4, funk::sim::kDemoMode);
        race.play(1000, [&](long long ms) {
            if (ms == 500) c.input(race.window);
            check(!race.window.last_had_menu, name + ": no F10 menu");
        });
        check(!race.run(), name + ": the demo was left");
        check(race.window.elapsed() == milliseconds(c.ends ? 500 : 1000), name + ": ends at once or not at all");
    }
}

RE_TEST_DATA(demo_race_loop_closes_when_the_race_is_over) {
    Race race(game_dir, 4, funk::sim::kDemoMode);
    race.drive_to_the_finish();
    race.close_after(milliseconds(10000));
    check(race.run(), "the race reached the finish");
    check(race.window.passes == 1, "at once, without the two seconds of the finish");
}

RE_TEST_DATA(race_loop_ends_after_the_given_seconds) {
    Race race(game_dir);
    race.options.seconds = 0.5;
    race.close_after(milliseconds(10000));
    check(!race.run(), "no finish");
    check(race.window.elapsed() == milliseconds(500), std::to_string(race.window.elapsed().count()) + " ms");
}

RE_TEST_DATA(race_loop_begins_with_the_loading_screen) {
    Race race(game_dir);
    race.options.zoom = nullptr;
    race.with_intro(menu_race());
    const unsigned before = race.sim.frames;
    const unsigned random = race.sim.random.state;
    std::vector<std::vector<std::uint8_t>> shown;  // the first two pictures, the last of the loading and of the zoom
    long long first_step = 0;
    race.play(7000, [&](long long ms) {
        if (ms == 4 || ms == 8 || ms == 4796 || ms == 5700) shown.push_back(race.window.last.pixels);
        if (ms == 5700) check(race.sim.random.state == random, "nothing of the race has moved");
        if (first_step == 0 && race.sim.frames != before) first_step = ms;
    });
    race.run();
    // 300 and 60 frames of 16 ms, then the first step of the race
    check(first_step >= 5760 && first_step <= 5800, "the first step at " + std::to_string(first_step) + " ms");
    check(shown.size() == 4, "pictures " + std::to_string(shown.size()));
    check(shown[0] != shown[1], "the bar comes with the second picture");
    check(shown[1] == shown[2], "and stays");
    check(shown[3] != shown[2], "the zoom");
}

RE_TEST_DATA(race_loop_loading_screen_asks_for_its_sounds_once) {
    struct Case {
        const char* name = "";
        funk::RaceSetup setup;
        const char* start = "";
    };
    for (const Case& c : {Case{"single", menu_race(), ""}, Case{"qualifying", cup_race(1, kQualifying), ", start 3228"},
                          Case{"heat", cup_race(0, "A-HAUPT"), ""}}) {
        const std::string name = c.name;
        Race race(game_dir);
        race.with_intro(c.setup);
        funk::audio::SoundLog sound;
        sound.enabled = true;
        bool spoken = false;
        sound.announcer_done = [&spoken] { return spoken; };
        race.intro.update(0, kNothing, sound);
        check(names_of(sound.take()) == std::string("music 0, start 3053 loop") + c.start, name + ": the start");
        for (int i = 0; i < 400; ++i) race.intro.update(1, kKey, sound);
        check(sound.take().empty() && race.intro.state() == funk::sim::RaceIntro::State::Bar,
              name + ": waits for the announcer, also with a key");
        spoken = true;
        race.intro.update(1, kNothing, sound);
        check(names_of(sound.take()) == "stop 3053, race music 0", name + ": the end");
    }
    // the first track of a cup has a line of its own before the laps
    Race race(game_dir);
    race.with_intro(cup_race(0, kQualifying));
    funk::audio::SoundLog sound;
    sound.enabled = true;
    race.intro.update(0, kNothing, sound);
    const funk::audio::SoundCommands commands = sound.take();
    check(commands.size() == 4 && commands[2].sound >= 3224 && commands[2].sound <= 3227 && commands[3].sound == 3228,
          names_of(commands));
}

RE_TEST_DATA(race_loop_loading_screen_is_heard) {
    Race race(game_dir);
    race.with_intro(menu_race());
    funk::audio::SoundSystem sound(game_dir, {0, 0, 0, 100});  // the piece of the track has the volume of the music
    sound.begin_race("FROGPOND", 0);
    race.options.sound = &sound;
    int peak = 0;
    race.window.on_wait = [&] {
        std::array<std::int16_t, 256> mixed{};
        sound.mix(mixed.data(), mixed.size() / 2);
        for (const std::int16_t sample : mixed) peak = std::max(peak, std::abs(int{sample}));
    };
    race.play(2000);
    race.run();
    check(peak > 0, "silent");
}

RE_TEST_DATA(race_loop_any_key_goes_on_from_the_loading_screen) {
    struct Case {
        const char* name;
        std::function<void(FakeWindow&)> input;
        bool goes_on;
    };
    for (const Case& c : {Case{"Space", [](FakeWindow& w) { w.press(re::kVkSpace); }, true},
                          Case{"the left button", [](FakeWindow& w) { w.click(); }, true},
                          Case{"the pad", [](FakeWindow& w) { w.press_on_the_pad(re::kVkReturn); }, true},
                          Case{"the right button", [](FakeWindow& w) { w.right_click(); }, false}}) {
        Race race(game_dir);
        race.with_intro(menu_race());
        const unsigned before = race.sim.frames;
        race.play(1600, [&](long long ms) {
            if (ms == 400) c.input(race.window);
        });
        race.run();
        check((race.sim.frames != before) == c.goes_on, std::string(c.name) + ": the race runs or not");
    }
}

RE_TEST_DATA(race_loop_question_waits_for_the_end_of_the_loading_screen) {
    Race race(game_dir);
    race.options.zoom = nullptr;
    race.with_intro(menu_race());
    const unsigned before = race.sim.frames;
    race.press_at(400, re::kVkEscape);
    race.press_at(2000, 'J');
    bool question = false;
    race.play(3000, [&](long long ms) {
        if (ms == 1900) question = race.window.last.pixels == race.with_notice("Rennen verlassen? (J/N)");
    });
    check(!race.run() && race.window.elapsed() == milliseconds(2000), "J leaves the race");
    check(question && race.sim.frames == before, "the race begins with the question");
}

RE_TEST_DATA(race_loop_loading_screen_stands_still_under_the_f10_menu) {
    Race race(game_dir);
    race.with_intro(menu_race());
    const unsigned before = race.sim.frames;
    race.press_at(400, re::kVkF10);
    race.press_at(8000, re::kVkEscape);
    bool menu = false;
    race.play(13000, [&](long long ms) {
        if (ms == 7000) menu = race.window.last_had_menu;
        if (ms == 13000) check(race.sim.frames == before, "the time under the menu does not count");
    });
    race.run();
    check(menu, "the menu is drawn");
}

RE_TEST_DATA(demo_race_loop_ends_on_the_loading_screen) {
    Race race(game_dir, 4, funk::sim::kDemoMode);
    race.with_intro(menu_race());
    race.press_at(400, re::kVkSpace);
    race.play(1000);
    check(!race.run() && race.window.elapsed() == milliseconds(400), "a key ends the demo");
}

RE_TEST_DATA(race_loop_zoom_begins_with_the_whole_track_and_ends_in_the_view) {
    const auto shows = [](const funk::Rect& r, int left, int top, int right, int bottom) {
        return r.x == left && r.y == top && r.right == right && r.bottom == bottom;
    };
    funk::IndexedImage backdrop;
    backdrop.width = 2400;
    backdrop.height = 1800;
    const funk::Point scroll{700, 900};
    using funk::sim::zoom_part;
    check(shows(zoom_part(0, backdrop, scroll, 800, 600), 0, 0, 2399, 1799), "the whole backdrop");
    check(shows(zoom_part(30, backdrop, scroll, 800, 600), 350, 450, 1949, 1649), "half way");
    check(shows(zoom_part(60, backdrop, scroll, 800, 600), 700, 900, 1499, 1499), "the view");
    check(shows(zoom_part(0, backdrop, scroll, 1200, 600), 0, 300, 2399, 1499), "a wide view is not stretched");

    // the last picture of the zoom is the backdrop at the place where the race begins, also before a split race
    for (const int mode : {0, 2}) {
        Race race(game_dir, 2, mode);
        const funk::Point target = race.picture.zoom_target();
        check(target.x >= 0 && target.x <= 1600 && target.y >= 0 && target.y <= 1200, "inside the backdrop");
        if (mode == 0) check(target.x == race.picture.scroll[0].x && target.y == race.picture.scroll[0].y, "the view");
    }
}

RE_TEST_DATA(race_loop_every_track_has_a_loading_screen) {
    const std::string data = game_dir + "/Data";
    std::string error;
    for (int number = 1; number <= 8; ++number) {
        funk::sim::RaceIntro intro;
        check(intro.load(data, number, error), error);
    }
    funk::sim::RaceIntro intro;
    check(!intro.load(data, 0, error) && !intro.load(data, 9, error), "another track has none");
}
