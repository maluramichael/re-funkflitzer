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

    bool pump() override {
        ++passes;
        return on_pass();
    }
    funk::WindowInput take_input() override { return std::exchange(input_, {}); }
    bool key_down(int vk) const override { return held.count(vk) != 0; }
    int width() const override { return client_width; }
    int height() const override { return client_height; }
    funk::PadButtons pad(int) override { return {}; }
    std::vector<int> pad_menu_keys() override { return {}; }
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
    funk::ui::InternalMenu menu;
    funk::RaceLoopOptions options;
    float zoom = 1.0f;

    explicit Race(const std::string& game_dir, int cars = 1)
        : picture(loaded(game_dir, cars), track, game_dir + "/Data"),
          session(game_dir, ""),
          menu(game_dir, session, default_settings(), true) {
        picture.settle();
        session.key_down = [this](int vk) { return window.key_down(vk); };
        options.keys = &session.keys;
        options.menu = &menu;
        options.zoom = &zoom;
        options.fonts = &fonts;
        options.clock = [this] { return window.now; };
    }

    bool run() { return funk::run_race_loop(window, sim, picture, track, options); }
    void close_after(milliseconds time) {
        window.on_pass = [this, time] { return window.elapsed() < time; };
    }
    // Without pictures up to the step after which the race is over.
    void drive_to_the_finish() {
        constexpr int kLimit = 20000;  // a lap takes about 2000 steps
        for (int step = 0; step < kLimit && !sim.is_over(); ++step) sim.step();
        check(sim.is_over(), "the computer driver finishes the lap");
    }

private:
    const funk::sim::RaceSim& loaded(const std::string& game_dir, int cars) {
        funk::sim::SimOptions with;
        with.game_dir = game_dir;
        with.vehicle_count = cars;
        with.human = with.autopilot = true;
        with.laps = 1;
        std::string error;
        check(sim.load(with, error), "race: " + error);
        check(funk::load_track(game_dir + "/Data", with.track, track, error), "track: " + error);
        check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
        return sim;
    }
};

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

RE_TEST_DATA(race_loop_escape_leaves_only_a_race_of_the_menus) {
    Race race(game_dir);
    race.window.held.insert(re::kVkEscape);
    race.close_after(milliseconds(100));
    check(!race.run(), "left before the finish");
    check(race.window.passes == 1 && race.window.pictures == 0, "at once");

    Race single(game_dir);
    single.options.keys = nullptr;
    single.window.held.insert(re::kVkEscape);
    single.close_after(milliseconds(100));
    check(!single.run(), "no finish");
    check(single.window.elapsed() == milliseconds(100), "-track: Escape does nothing");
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
    race.options.keys = nullptr;
    check(race.run(), "-track: closed after the finish");
    check(race.window.elapsed() == milliseconds(10000), "-track: stays until the window is closed");
}

RE_TEST_DATA(race_loop_leaving_after_the_finish_keeps_the_result) {
    Race race(game_dir);
    race.drive_to_the_finish();
    race.window.on_pass = [&] {
        if (race.window.elapsed() == milliseconds(500)) race.window.held.insert(re::kVkEscape);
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

RE_TEST_DATA(race_loop_ends_after_the_given_seconds) {
    Race race(game_dir);
    race.options.seconds = 0.5;
    race.close_after(milliseconds(10000));
    check(!race.run(), "no finish");
    check(race.window.elapsed() == milliseconds(500), std::to_string(race.window.elapsed().count()) + " ms");
}
