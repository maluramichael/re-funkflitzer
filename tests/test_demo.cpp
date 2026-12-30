// The demo race of the main menu (Race::m_mode 4): its field, whom the view follows, the texts and when it is over.
#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "flow/cup.h"
#include "flow/field.h"
#include "flow/session.h"
#include "gfx/hud.h"
#include "re/test.h"
#include "sim/blend.h"
#include "sim/race_hud.h"
#include "sim/race_picture.h"
#include "sim/race_runner.h"
#include "sim/race_sim.h"
#include "ui/menu_flow.h"
#include "ui/menu_screen.h"
#include "world/track.h"

using re::test::check;

namespace {

constexpr int kSuperCup = 2;
constexpr bool kAutopilot = false;
constexpr bool kNames = false;
constexpr bool kShift = false;
constexpr bool kCtrl = false;

enum class End { AfterLaps, ByTime };

// Four computer cars on frogpond for one lap.
struct DemoRace {
    funk::RaceSetup setup;
    funk::sim::RaceSim sim;
    funk::Track track;

    explicit DemoRace(const std::string& game_dir, End end = End::AfterLaps) {
        setup.demo = true;
        setup.track = "FROGPOND";
        setup.laps = 1;
        setup.fixed_laps = end == End::AfterLaps;
        for (const char* name : {"Servo", "Ace", "Rayla", "Flash"}) {
            funk::RacerEntry entry;
            entry.name = name;
            entry.human = setup.entries.empty();  // must not count in a demo
            setup.entries.push_back(entry);
        }
        std::string error;
        check(sim.load(funk::sim::options_for(setup, game_dir, 0x00dc046e, kAutopilot), error), "load: " + error);
        check(funk::load_track(game_dir + "/Data", setup.track, track, error), "track: " + error);
    }

    int finished() const {
        return static_cast<int>(
            std::count_if(sim.vehicles.begin(), sim.vehicles.end(), [](const auto& v) { return v.is_finished(); }));
    }
};

struct Area {
    int left, right, top, bottom;
};

// Pixels that a text has set there.
int text_pixels(const funk::Image& image, const Area& area) {
    int set = 0;
    for (int y = area.top; y < area.bottom; ++y) {
        for (int x = area.left; x < area.right; ++x) set += (image.at(x, y) >> 24) != 0;
    }
    return set;
}

constexpr int kDemoSteps = 90'000 / 16;  // 90 s of menu steps

// Remembers the races it was asked to run.
struct RecordingRunner : funk::RaceRunner {
    std::vector<funk::RaceSetup> races;
    funk::RaceResult run(const funk::RaceSetup& setup) override {
        races.push_back(setup);
        return {};
    }
};

// The main menu with the mouse at rest.
struct IdleMenu {
    funk::ui::Resources resources;
    funk::Session session;
    RecordingRunner runner;
    funk::ui::MenuFlow flow{resources, session, runner};
    funk::ui::MouseState mouse;

    explicit IdleMenu(const std::string& game_dir) : session(game_dir, "") {
        std::string error;
        check(resources.open(game_dir, error), "open: " + error);
        flow.start();
        flow.step(mouse);
    }

    void wait(int steps) {
        for (int i = 0; i < steps; ++i) flow.step(mouse);
    }
};

}  // namespace

RE_TEST_DATA(demo_starts_after_90_seconds_without_the_mouse) {
    IdleMenu menu(game_dir);
    menu.wait(kDemoSteps - 2);
    check(menu.runner.races.empty(), "not before 90 seconds");
    menu.wait(2);
    check(menu.runner.races.size() == 1, "one demo");
    const funk::RaceSetup& race = menu.runner.races.at(0);
    check(race.demo && race.entries.size() == 4, "a demo of four computer cars");
    check(menu.flow.page() == "MainMenu.tbi", "back in the main menu, without results");
    check(menu.session.race.entries.empty() && menu.session.result.order.empty(), "nothing of it is kept");
    menu.wait(kDemoSteps);
    check(menu.runner.races.size() == 2, "and again after another 90 seconds");
}

RE_TEST_DATA(demo_wait_starts_again_with_the_mouse_and_not_with_keys) {
    IdleMenu menu(game_dir);
    menu.wait(kDemoSteps * 8 / 9);  // 80 s
    menu.mouse.x = 1;
    menu.wait(kDemoSteps - 2);
    check(menu.runner.races.empty(), "a movement starts the 90 seconds again");
    menu.mouse.buttons = 8;
    menu.wait(1);
    menu.mouse.buttons = 0;
    menu.wait(kDemoSteps - 2);
    check(menu.runner.races.empty(), "so does a held button");
    menu.flow.key('A', 'a', kShift, kCtrl);
    menu.wait(2);
    check(menu.runner.races.size() == 1, "a key does not");
}

RE_TEST_DATA(demo_does_not_start_where_it_is_not_allowed) {
    IdleMenu menu(game_dir);
    menu.session.demo_allowed = false;
    menu.wait(kDemoSteps * 2);
    check(menu.runner.races.empty(), "no demo in unattended runs");
}

RE_TEST_DATA(demo_field_has_four_computer_drivers_on_a_super_cup_track) {
    funk::Session session(game_dir, "");
    session.prefs.computer_vehicle = 1;  // the car type of the option page does not count
    std::set<std::string> super_cup, tracks, first_drivers;
    for (const funk::CupTrack& track : funk::cup_tracks(kSuperCup, session.game_ini, session.tracks, session.random))
        super_cup.insert(track.name);
    std::set<int> cars;
    for (unsigned seed = 1; seed <= 60; ++seed) {
        session.random.seed(seed);
        const funk::RaceSetup race = funk::demo_field(session);
        std::set<std::string> names;
        for (const funk::RacerEntry& entry : race.entries) {
            check(!entry.human && entry.grid == -1, entry.name + ": a computer, on the grid in the order of the draws");
            names.insert(entry.name);
            cars.insert(entry.vehicle);
        }
        check(race.entries.size() == 4 && names.size() == 4, "four different drivers");
        tracks.insert(race.track);
        first_drivers.insert(race.entries.at(0).name);
    }
    check(!super_cup.empty() && tracks == super_cup, "the tracks of the super cup, each of them");
    check(first_drivers.size() > 5 && cars.size() == 4, "drivers and car types are random");
}

RE_TEST_DATA(demo_field_takes_the_options_and_leaves_the_session) {
    funk::Session session(game_dir, "");
    session.prefs.race_length = 3;
    session.prefs.race_type = 1;
    const funk::RaceSetup race = funk::demo_field(session);
    check(race.demo && !race.easy, "a demo, the computer cars drive hard");
    check(race.laps == 3 && !race.fixed_laps, "laps and race type of the options");
    check(!race.track_title.empty(), "the title of the track");
    check(session.race.entries.empty() && session.race.track.empty(), "the race of the menus stays");
}

RE_TEST_DATA(demo_has_no_human) {
    const DemoRace demo(game_dir);
    check(demo.sim.is_demo() && demo.sim.vehicles.size() == 4, "a demo of four cars");
    check(demo.sim.players().empty(), "no car is human");
    for (const auto& car : demo.sim.vehicles) check(car.control == 2, car.view_name + " is steered by the computer");
}

RE_TEST_DATA(demo_view_goes_to_the_next_car_every_600_steps) {
    DemoRace demo(game_dir);
    funk::sim::RacePicture picture(demo.sim, demo.track, game_dir + "/Data");
    picture.settle();
    constexpr int kSteps = 2400;
    for (int step = 1; step <= kSteps; ++step) {
        demo.sim.step();
        picture.follow();
        const auto views = picture.parts();
        const int expected = step / 600 % 4;
        if (views.size() == 1 && views[0].vehicle == expected && views[0].width == picture.view_width) continue;
        check(false, "step " + std::to_string(step) + ": one whole view of car " + std::to_string(expected));
        return;
    }
}

// The pictures between two steps move the view along with its car, but not from one car to the next.
RE_TEST_DATA(demo_view_cuts_between_two_steps) {
    DemoRace demo(game_dir);
    std::vector<funk::Point> scroll{{100, 100}};
    funk::sim::Blend blend;
    blend.remember(demo.sim, scroll);
    scroll = {{110, 100}};
    blend.apply(demo.sim, 0.5f, scroll);
    check(scroll[0].x == 105, "half of the way with the car");
    blend.restore(demo.sim, scroll);
    scroll = {{110, 700}};
    blend.apply(demo.sim, 0.5f, scroll);
    check(scroll[0].x == 110 && scroll[0].y == 700, "at the next car at once");
}

RE_TEST_DATA(demo_texts_are_at_the_left_and_at_the_bottom) {
    DemoRace demo(game_dir);
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
    funk::sim::RacePicture picture(demo.sim, demo.track, game_dir + "/Data");
    check(picture.flip_view, "other races have the text of player 1 at the right");
    const int width = picture.view_width, height = picture.view_height;
    bool shown = false, hidden = false;
    for (int step = 0; step < 64; ++step) {
        demo.sim.step();
        funk::Image texts(width, height, 0);
        funk::sim::draw_race_texts(texts, fonts, demo.sim, picture, kNames);
        check(text_pixels(texts, {0, width / 3, 0, 60}) > 0, "name and lap at the left");
        check(text_pixels(texts, {width * 2 / 3, width, 0, 60}) == 0, "nothing at the right");
        const bool line = text_pixels(texts, {0, width, height - fonts.small.height - 1, height}) > 0;
        check(line == (((demo.sim.frames >> 4) & 1) != 0), "the line at the bottom blinks");
        (line ? shown : hidden) = true;
    }
    check(shown && hidden, "both states of the line");
}

// Every finish starts the end delay anew, at its end the best car still on the course is finished.
RE_TEST_DATA(demo_is_over_three_seconds_after_the_last_finish) {
    DemoRace demo(game_dir);
    constexpr int kLimit = 20000, kEndDelay = 180;
    int finished = 0, last_finish = 0, step = 0;
    while (step < kLimit && !demo.sim.is_over()) {
        demo.sim.step();
        ++step;
        if (demo.finished() == finished) continue;
        if (finished > 0) check(step - last_finish <= kEndDelay, "the cars finish at most three seconds apart");
        finished = demo.finished();
        last_finish = step;
    }
    check(finished == 4, "four cars finish: " + std::to_string(finished));
    // a car over the line counts the first step down at once, one finished by the delay does not
    check(step - last_finish == kEndDelay || step - last_finish == kEndDelay - 1,
          "over after " + std::to_string(step - last_finish) + " steps");
}

RE_TEST_DATA(demo_by_time_never_ends_by_itself) {
    DemoRace demo(game_dir, End::ByTime);
    constexpr int kSteps = 15000;  // a minute of 3600 steps, then the lap under way
    for (int step = 0; step < kSteps; ++step) demo.sim.step();
    check(demo.finished() == 4 && !demo.sim.is_over(), "all cars have finished, the race goes on");
}

RE_TEST_DATA(demo_wait_starts_again_with_another_program_and_a_new_window_size) {
    RecordingRunner runner;
    funk::ui::MenuScreen screen(game_dir, "", &runner);
    funk::WindowInput input;
    const auto wait = [&](int steps) {
        for (int i = 0; i < steps; i += 10) screen.update(input, 160);  // ten steps of 16 ms
    };
    screen.frame(800, 600);
    wait(kDemoSteps - 100);
    input.focused = false;
    wait(kDemoSteps - 100);
    check(runner.races.empty(), "switching the program starts the 90 seconds again");
    screen.frame(1024, 768);
    wait(kDemoSteps - 100);
    check(runner.races.empty(), "so does a new window size");
    input.minimized = true;
    wait(kDemoSteps * 2);
    check(runner.races.empty(), "no demo while the window is minimised");
    input.minimized = false;
    wait(kDemoSteps + 100);
    check(runner.races.size() == 1, "then it starts");
}
