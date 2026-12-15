// The way through the menus with clicks: main menu, name, track, car, paint, race, results, main menu.
#include "flow/race_setup.h"
#include "re/test.h"
#include "ui/menu_flow.h"

using re::test::check;
using funk::ui::MouseState;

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
