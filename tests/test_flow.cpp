// The way through the menus with clicks: main menu, name, track, car, paint, race, results, main menu.
#include "flow/race_setup.h"
#include "gfx/letterbox.h"
#include "re/test.h"
#include "sim/race_runner.h"
#include "ui/menu_flow.h"
#include "ui/menu_screen.h"

using funk::ui::MouseState;
using re::test::check;

namespace {

// Moves the pointer over the control, presses and releases, then lets the page run until it goes on (or 400 steps).
std::string click(funk::ui::MenuFlow& flow, int id) {
    const std::string before = flow.page();
    const int races = flow.races();
    funk::ui::Control* c = flow.current().page().find(id);
    if (c == nullptr) return "no control " + std::to_string(id) + " on " + before;
    MouseState over;
    over.x = c->x + c->width / 2;
    over.y = c->y + c->height / 2;
    flow.step(over);
    over.buttons = 2;
    flow.step(over);
    over.buttons = 0;
    for (int i = 0; i < 400 && flow.page() == before && flow.races() == races && !flow.quit(); ++i) flow.step(over);
    return flow.page();
}

}  // namespace

RE_TEST_DATA(menu_flow_from_main_menu_to_results_and_back) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    session.random.seed(1);
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(flow.page() == "MainMenu.tbi", "starts in the main menu");

    check(click(flow, 0x837) == "enter_name.tbi", "Gegen den Computer asks for the name");
    check(session.mode == 0 && session.human_count == 1, "one human, against the computer");
    check(click(flow, 0x70c) == "track_select.tbi", "taking the name goes to the tracks");
    check(session.profile(1).name == "Michael", "the player of the seat");
    check(click(flow, 0x9c6) == "track_select.tbi", "choosing a track stays on the page");
    check(click(flow, 0x9ce) != "track_select.tbi", "Weiter goes to the cars");
    check(session.race.track == "UNDERCON", "the second track: " + session.race.track);
    const std::string garage = flow.page();
    check(garage.rfind("main_", 0) == 0, "the garage: " + garage);
    check(click(flow, 0xa2f).rfind("paint_", 0) == 0, "Weiter goes to the paint shop");
    const std::string results = click(flow, 0xa98);
    check(results == "race_results.tbi", "the race ran and its results show: " + results);
    check(flow.races() == 1 && session.race.entries.size() == 4, "a race of four cars");
    check(session.result.finished && session.result.order.size() == 4, "a result for every car");
    check(click(flow, 0x8fd) == "MainMenu.tbi", "back in the main menu");
}

RE_TEST_DATA(menu_flow_name_taken_and_back) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x839) == "enter_name.tbi", "against a friend: two humans");
    check(session.human_count == 2 && session.mode == 2, "mode 2");
    check(click(flow, 0x70b) == "MainMenu.tbi", "Zurück leaves to the main menu");
}

// The window path: pointer positions in window pixels (the page scaled by 2 and centred), a press, steps of 16 ms.
RE_TEST_DATA(menu_screen_takes_window_input) {
    funk::ui::MenuScreen screen(game_dir, "");
    std::string error;
    check(screen.ok(error), "open: " + error);
    const funk::Image first = screen.frame(1700, 1300);
    check(first.width == 1700 && first.height == 1300, "the frame has the window's size");
    funk::ui::Control* c = screen.flow().current().page().find(0x837);
    check(c != nullptr, "the first choice");
    const int scale = 2, ox = (1700 - 800 * scale) / 2, oy = (1300 - 600 * scale) / 2;
    funk::WindowInput in;
    in.mouse_x = ox + (c->x + c->width / 2) * scale;
    in.mouse_y = oy + (c->y + c->height / 2) * scale;
    screen.update(in, 16);
    in.pressed = true;
    screen.update(in, 1);  // less than a step: the press is not lost
    in.pressed = false;
    for (int i = 0; i < 60 && screen.flow().page() == "MainMenu.tbi"; ++i) screen.update(in, 16);
    check(screen.flow().page() == "enter_name.tbi", "the click opens the name page: " + screen.flow().page());
    // a key goes to the page without trouble
    funk::WindowInput typed;
    typed.keys.push_back({0, 'A', false, false});
    screen.update(typed, 16);
    check(!screen.quit(), "no quit");
}

// The same way with the simulation instead of the stand-in: the race is driven to its end and the results are its
// places and times.
RE_TEST_DATA(menu_flow_runs_a_simulated_race) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    session.random.seed(1);
    session.prefs.race_length = 1;
    funk::sim::SimRaceRunner runner(game_dir);
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    click(flow, 0x837);
    click(flow, 0x70c);
    click(flow, 0x9ce);
    click(flow, 0xa2f);
    check(click(flow, 0xa98) == "race_results.tbi", "the race ran: " + runner.error);
    check(session.result.finished && session.result.order.size() == session.race.entries.size(), "every car placed");
    bool places_differ = true;
    for (std::size_t i = 1; i < session.result.order.size(); i++) {
        const funk::RacerResult& a = session.result.order[i - 1];
        const funk::RacerResult& b = session.result.order[i];
        places_differ = places_differ && a.entry != b.entry && a.time <= b.time && a.laps_done == 1;
    }
    check(places_differ, "one lap each, the faster first");
}

// The menus put the player on a random place of the grid; the race ends when the player is through, wherever they
// started.
RE_TEST_DATA(sim_race_with_the_player_on_the_third_place_ends) {
    funk::RaceSetup setup;
    setup.track = "FROGPOND";
    setup.laps = 1;
    const char* names[4] = {"Herb", "Ace", "Michael", "Louie"};
    const int cars[4] = {4, 1, 1, 4};
    for (int i = 0; i < 4; i++) {
        funk::RacerEntry e;
        e.name = names[i];
        e.human = i == 2;
        e.vehicle = cars[i];
        e.paint = 2;
        setup.entries.push_back(e);
    }
    funk::sim::SimRaceRunner runner(game_dir);
    const funk::RaceResult result = runner.run(setup);
    check(runner.error.empty(), "loads: " + runner.error);
    check(result.finished && result.order.size() == 4, "the race ends");
    bool player_placed = false;
    for (const funk::RacerResult& r : result.order) player_placed = player_placed || (r.entry == 2 && r.laps_done == 1);
    check(player_placed, "the player is in the results with one lap");
}

// Section 5 of the playbook: whole factors where they keep three quarters of the size, never rounded up (the menus
// have buttons at their edges), fractional below that.
RE_TEST(letterbox_scale_of_the_menus) {
    using funk::fit_scale;
    check(fit_scale(800, 600, 800, 600) == 1.0f, "800x600: 1");
    check(fit_scale(1920, 1080, 800, 600) == 1.8f, "1920x1080: 1.8, a whole 1 would be too small");
    check(fit_scale(1700, 1300, 800, 600) == 2.0f, "1700x1300: 2");
    check(fit_scale(2560, 1440, 800, 600) == 2.0f, "2560x1440: 2 (2.4)");
    check(fit_scale(3840, 2160, 800, 600) == 3.0f, "3840x2160: 3 (3.6), not rounded up to 4");
    check(fit_scale(640, 480, 800, 600) == 0.8f, "640x480: 0.8");
    const funk::Placement at = funk::place(1920, 1080, 800, 600);
    check(at.x == 240 && at.y == 0 && at.width == 1440 && at.height == 1080, "1920x1080: centred, full height");
    funk::Image page(800, 600, 0xFFFFFFFFu);
    const funk::Image blurred = funk::letterbox(page, 1920, 1080, at, true);
    const funk::Image black = funk::letterbox(page, 1920, 1080, at, false);
    check(blurred.at(10, 500) == 0xFF7F7F7Fu, "blurred border: the page at half brightness");
    check(black.at(10, 500) == 0xFF000000u, "black border");
    check(blurred.at(960, 540) == 0xFFFFFFFFu, "the page itself");
}
