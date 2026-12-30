// The way through the menus with clicks: main menu, name, track, car, paint, race, results, main menu.
#include <cstdlib>
#include <filesystem>

#include "flow/race_setup.h"
#include "gfx/image.h"
#include "gfx/letterbox.h"
#include "re/test.h"
#include "sim/race_runner.h"
#include "ui/menu_flow.h"
#include "ui/menu_screen.h"

using funk::DriveControl;
using funk::ui::MouseState;
using re::test::check;

namespace {

// Moves the pointer over the control, presses and releases, then lets the page run until it goes on (or 400 steps).
// A press and release on the control, three steps.
void press(funk::ui::MenuFlow& flow, int id) {
    funk::ui::Control* c = flow.current().page().find(id);
    if (c == nullptr) return;
    MouseState over;
    over.x = c->x + c->width / 2;
    over.y = c->y + c->height / 2;
    flow.step(over);
    over.buttons = 2;
    flow.step(over);
    over.buttons = 0;
    flow.step(over);
}

// With FUNKFLITZER_SHEETS=<folder>: the page as it is now into <folder>/<name>.bmp, for looking at it.
void shot(funk::ui::MenuFlow& flow, const std::string& name) {
    const char* folder = std::getenv("FUNKFLITZER_SHEETS");
    if (folder == nullptr) return;
    funk::ui::Canvas canvas(flow.current().width(), flow.current().height());
    flow.current().draw(canvas);
    check(funk::save_bmp(canvas.to_image(flow.current().palette()), std::string(folder) + "/" + name + ".bmp"),
          "write " + name);
}

// What the active device of player 1 or 2 has on a control.
std::string bound(const funk::Session& session, std::size_t player, DriveControl control) {
    return session.bindings[player].active_words(control);
}

// A key goes down that types nothing.
void key_down(funk::ui::MenuFlow& flow, int vk) {
    flow.key(vk, 0, false, false);
}

enum class Buttons { kNone, kLeftPressed, kLeftHeld, kRightPressed, kRightHeld };

// The mouse moved by dx, dy with a button that has just gone down or was down before.
funk::WindowInput mouse_at(int dx, int dy, Buttons buttons = Buttons::kNone) {
    funk::WindowInput input;
    input.mouse_dx = dx;
    input.mouse_dy = dy;
    input.pressed = buttons == Buttons::kLeftPressed;
    input.held = input.pressed || buttons == Buttons::kLeftHeld;
    input.right_pressed = buttons == Buttons::kRightPressed;
    input.right_held = input.right_pressed || buttons == Buttons::kRightHeld;
    return input;
}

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
    if (!c) return;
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

// The buttons of a step: 2 for the press, then 8 (auto repeat) in every step while the left button is held.
RE_TEST_DATA(held_button_repeats_until_the_release) {
    funk::ui::MenuScreen screen(game_dir, "");
    std::string error;
    check(screen.ok(error), "open: " + error);
    screen.frame(800, 600);
    const auto buttons = [&screen] { return screen.flow().current().page().mouse.buttons; };
    funk::WindowInput in;
    in.mouse_x = in.mouse_y = 1;  // on no control
    screen.update(in, 16);
    in.pressed = in.held = true;
    screen.update(in, 16);
    check(buttons() == 2, "the press: " + std::to_string(buttons()));
    in.pressed = false;
    screen.update(in, 16);
    check(buttons() == 8, "held: " + std::to_string(buttons()));
    screen.update(in, 48);
    check(buttons() == 8, "every step while held: " + std::to_string(buttons()));
    in.held = false;
    screen.update(in, 16);
    check(buttons() == 0, "released: " + std::to_string(buttons()));

    funk::ui::Control* c = screen.flow().current().page().find(0x837);
    check(c != nullptr, "the first choice");
    if (!c) return;
    in.mouse_x = c->x + c->width / 2;
    in.mouse_y = c->y + c->height / 2;
    screen.update(in, 16);
    in.pressed = in.held = true;
    screen.update(in, 16);
    in.pressed = false;
    for (int i = 0; i < 60 && screen.flow().page() == "MainMenu.tbi"; ++i) screen.update(in, 16);
    check(screen.flow().page() == "enter_name.tbi", "the click opens the name page: " + screen.flow().page());
    screen.update(in, 16);
    check(buttons() == 0, "still held, but the new page gets nothing: " + std::to_string(buttons()));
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

// A click hits the page pixel under the middle of the window pixel, and that is the one drawn there. 1200x900 is the
// factor 1.5: page pixels are two and one window pixels wide in turn, (2w + 1) / 3 in whole numbers.
RE_TEST(letterbox_click_hits_the_pixel_shown) {
    funk::Image page(800, 600, 0);
    for (int y = 0; y < page.height; ++y)
        for (int x = 0; x < page.width; ++x)
            page.pixels[static_cast<std::size_t>(y) * page.width + x] = 0xFF000000u | (y << 12) | x;

    const funk::Placement half = funk::place(1200, 900, 800, 600);
    check(half.scale == 1.5f && half.x == 0 && half.y == 0, "1200x900: factor 1.5, no border");
    int px = -1, py = -1;
    // a button from (101, 201): its first window pixel is (151, 301), the one before belongs to the page
    check(funk::to_picture(half, 151, 301, 800, 600, px, py) && px == 101 && py == 201, "the edge of the button");
    check(funk::to_picture(half, 150, 300, 800, 600, px, py) && px == 100 && py == 200, "one pixel before it");
    int wrong = 0;
    for (int w = 0; w < 1200; ++w) wrong += !funk::to_picture(half, w, 0, 800, 600, px, py) || px != (2 * w + 1) / 3;
    check(wrong == 0, "columns off at 1.5: " + std::to_string(wrong));

    const int sizes[][2] = {{1200, 900}, {1028, 749}, {1920, 1080}, {1367, 771}, {640, 480}, {800, 600}, {1700, 1300}};
    for (const auto& size : sizes) {
        const funk::Placement at = funk::place(size[0], size[1], 800, 600);
        const funk::Image shown = funk::letterbox(page, size[0], size[1], at, false);
        int off = 0;
        for (int y = 0; y < size[1]; ++y) {
            for (int x = 0; x < size[0]; ++x) {
                const bool hit = funk::to_picture(at, x, y, 800, 600, px, py);
                const bool inside = x >= at.x && y >= at.y && x < at.x + at.width && y < at.y + at.height;
                off += hit != inside || shown.at(x, y) != (hit ? page.at(px, py) : 0xFF000000u);
            }
        }
        check(off == 0, std::to_string(size[0]) + "x" + std::to_string(size[1]) + ": clicks beside the picture " +
                            std::to_string(off));
    }
}

// The same through the menu screen: the first window pixel of a button at the factor 1.5 is on it, the one before not.
RE_TEST_DATA(menu_screen_button_edge_at_one_and_a_half) {
    funk::ui::MenuScreen screen(game_dir, "");
    std::string error;
    check(screen.ok(error), "open: " + error);
    screen.frame(1200, 900);
    const funk::ui::Page& page = screen.flow().current().page();
    const funk::ui::Control* c = screen.flow().current().page().find(0x837);
    check(c != nullptr, "the first choice");
    if (!c) return;
    funk::WindowInput in;
    in.mouse_y = (c->y + c->height / 2) * 3 / 2;
    int wrong = 0;
    for (int w = 0; w < 1200; ++w) {
        in.mouse_x = w;
        screen.update(in, 16);
        const int x = (2 * w + 1) / 3;
        wrong += page.mouse.x != x || c->contains(page.mouse.x, page.mouse.y) != (x >= c->x && x < c->x + c->width);
    }
    check(wrong == 0, "window columns that hit another page pixel: " + std::to_string(wrong));
}

// MONEY typed in the upgrade shop gives the player 'i cheat' 200 dollars and nobody else.
RE_TEST_DATA(cheats_money_in_the_upgrade_shop) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    for (const bool cheater : {true, false}) {
        funk::Session session(game_dir, "");
        session.random.seed(3);
        funk::StubRaceRunner runner;
        funk::ui::MenuFlow flow(resources, session, runner);
        flow.start();
        click(flow, 0x838);
        click(flow, 0x2712);
        if (session.profile(1).cup.active) click(flow, 0x1fa6);
        click(flow, 0x6a6);
        click(flow, 0xa2f);
        check(click(flow, 0xa98) == "upgrade.tbi", "the shop: " + flow.page());
        session.profile(1).name = cheater ? "i cheat" : "Homer";
        const int before = session.profile(1).cup.players.at(0).credits;
        for (const char c : std::string("money")) flow.key(0, c, false, false);
        const int gained = session.profile(1).cup.players.at(0).credits - before;
        check(gained == (cheater ? std::min(20000, 99999 - before) : 0), "gained " + std::to_string(gained));
    }
}

// A whole cup of the amateur tracks: sign-in, a new cup instead of the one under way, car and paint, then on every
// track the upgrade shop, the ranking, the qualifying and the heat; at the end the final list and the rostrum.
RE_TEST_DATA(menu_flow_plays_a_whole_cup) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    session.random.seed(3);
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x838) == "circ_signin.tbi", "Streckenrennen asks for the player of the cup");
    click(flow, 0x2712);
    if (session.profile(1).cup.active) {  // the player has a cup under way: the dialog asks, a new one is wanted
        check(click(flow, 0x1fa6) == "circuit_sel.tbi", "a new cup: the cup kinds");
    }
    check(flow.page() == "circuit_sel.tbi", "the cup kinds: " + flow.page());
    check(!session.profile(1).cup.active, "the old cup is gone");
    check(click(flow, 0x6a6).rfind("main_", 0) == 0, "the cup starts with the garage");
    const funk::Cup& cup = session.profile(1).cup;
    check(cup.active && cup.tracks.size() == 4 && cup.players.size() == 16, "four tracks, sixteen players");
    check(cup.tracks[0].name == "FROGPOND" && cup.tracks[3].name == "BACKYARD", "the amateur tracks");
    check(click(flow, 0xa2f).rfind("paint_", 0) == 0, "paint shop");
    const int credits = session.profile(1).credits;
    for (int track = 0; track < 4; ++track) {
        check(click(flow, 0xa98 * (track == 0) + 0xaf5 * (track != 0)) == (track == 0 ? "upgrade.tbi" : "NextRace.tbi"),
              "track " + std::to_string(track) + ": " + flow.page());
        if (track == 0) check(click(flow, 0xaf5) == "NextRace.tbi", "the ranking before the first track");
        check(cup.current == track && cup.in_heats == 0, "the qualifying of track " + std::to_string(track));
        check(click(flow, 0x89a) == "heat_results.tbi" && session.cup_stage == 0, "the qualifying ran");
        check(session.race.laps == std::max(1, session.prefs.race_length * 6 / 10) && session.race.entries.size() == 4,
              "a group of four, 6/10 of the laps");
        check(cup.in_heats == 1, "the heats are drawn");
        check(click(flow, 0x76d) == "heat_results.tbi" && session.cup_stage == 1, "the heat ran");
        check(session.race.laps == session.prefs.race_length, "the heat has the full laps");
        const std::string next = click(flow, 0x76d);
        check(next == (track < 3 ? "upgrade.tbi" : "heat_results.tbi"), "after the heat: " + next);
    }
    check(flow.races() == 8, "eight races: " + std::to_string(flow.races()));
    check(session.cup_stage == 2 && session.profile(1).won_place >= 1, "the end of the cup and the player's place");
    check(session.profile(1).credits > credits, "prize money");
    int points = 0;
    for (const funk::CupPlayer& p : cup.players) points += p.points;
    check(points == 4 * (20 + 17 + 15 + 13 + 12 + 11 + 10 + 9 + 8 + 7 + 6 + 5 + 4 + 3 + 2 + 1) + 4 * 3, "the points");

    // the cup as the file keeps it
    const auto bytes = funk::write_player_file(session.profile(1));
    funk::PlayerFile back;
    check(funk::read_player_file({bytes.data(), bytes.size()}, back, error), error);
    check(back.cup.players.size() == 16 && back.cup.tracks.size() == 4 &&
              back.cup.players[5].points == cup.players[5].points && back.cup.tracks[2].title == cup.tracks[2].title &&
              back.won_place == session.profile(1).won_place,
          "the file has the cup");

    const std::string after = click(flow, 0x76d);
    if (after == "circuit_results.tbi") check(click(flow, 0x44d) == "MainMenu.tbi", "the rostrum, then the main menu");
    check(flow.page() == "MainMenu.tbi" && !session.profile(1).cup.active, "the cup is over: " + flow.page());
}

// The option pages: the race page from the main menu, a choice and a tab, a slider on the sound page, saving writes the
// settings that the next start reads.
RE_TEST_DATA(menu_flow_option_pages_save) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const std::string save_dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_prefs").string();
    std::filesystem::remove_all(save_dir);
    funk::Session session(game_dir, save_dir);
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    int told = 0;
    flow.on_prefs = [&](const funk::Prefs&) { ++told; };
    flow.start();
    check(click(flow, 0x83a) == "prefs_controls.tbi", "Optionen opens the controls: " + flow.page());
    check(click(flow, 0x4b4) == "prefs_race.tbi", "the race tab");
    click(flow, 0x587);
    check(session.prefs.race_length == 3,
          "the third lap choice is 3 laps: " + std::to_string(session.prefs.race_length));
    click(flow, 0x57f);
    check(session.prefs.power_ups == 1, "the second box choice");
    click(flow, 0x57e);
    check(session.prefs.power_ups == 0, "the first box choice: no boxes");
    shot(flow, "prefs_race");
    check(click(flow, 0x59d) == "prefs_sounds.tbi", "the sound tab");
    funk::ui::Control* music = flow.current().page().find(0x5e8);
    check(music != nullptr, "the music slider");
    if (music != nullptr) {
        funk::ui::MouseState at;
        at.x = music->x + music->width / 4;
        at.y = music->y + music->height / 2;
        at.buttons = 2;
        flow.step(at);
        check(session.prefs.music_volume > 15 && session.prefs.music_volume < 35,
              "a click at a quarter: " + std::to_string(session.prefs.music_volume));
    }
    shot(flow, "prefs_sounds");
    check(click(flow, 0x5df) == "prefs_graphics.tbi", "the graphics tab");
    shot(flow, "prefs_graphics");
    session.prefs.game_pad = 1;  // the switch of the controls page
    check(click(flow, 0x524) == "MainMenu.tbi" && told == 1, "saved, back in the main menu");
    const funk::Prefs back = funk::Prefs::load(game_dir, save_dir);
    check(back.race_length == 3 && back.power_ups == 0 && back.music_volume == session.prefs.music_volume &&
              back.game_pad == 1,
          "the next start reads them");
    std::filesystem::remove_all(save_dir);
}

// "Cancel" on an option page takes back what was changed since the options were opened.
RE_TEST_DATA(menu_flow_option_pages_cancel) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    int told = 0;
    flow.on_prefs = [&](const funk::Prefs&) { ++told; };
    flow.start();
    const int laps = session.prefs.race_length;
    check(click(flow, 0x83a) == "prefs_controls.tbi" && click(flow, 0x4b4) == "prefs_race.tbi", "the race page");
    click(flow, laps == 9 ? 0x585 : 0x58d);
    check(session.prefs.race_length != laps, "changed");
    session.prefs.game_pad = 1;
    check(click(flow, 0x59b) == "MainMenu.tbi", "cancel goes to the main menu");
    check(session.prefs.race_length == laps && session.prefs.game_pad == 0 && told == 0, "and takes the change back");
}

// The controls page: the main menu opens it, a click on the field of the brake and a key bind the key, which leaves the
// control that had it; saving writes control1.ini of the save folder, which the next start reads.
RE_TEST_DATA(menu_flow_controls_page_binds_a_key) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const std::string save_dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_keys").string();
    std::filesystem::remove_all(save_dir);
    funk::Session session(game_dir, save_dir);
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x83a) == "prefs_controls.tbi", "Optionen opens the controls: " + flow.page());
    check(bound(session, 0, DriveControl::kAccelerate) == "W", "W accelerates (control1.ini of the game)");
    press(flow, 0x4c4);
    key_down(flow, 'W');
    check(bound(session, 0, DriveControl::kBrake) == "W" && bound(session, 0, DriveControl::kAccelerate).empty(),
          "W brakes now, accelerate is free");
    press(flow, 0x4c1);
    key_down(flow, 0x1b);  // Escape is never bound
    key_down(flow, 0x26);
    check(bound(session, 0, DriveControl::kAccelerate) == "Up", "Up accelerates");
    check(funk::german_binding_text(bound(session, 0, DriveControl::kAccelerate)) == "Aufw\xe4rts", "German name");
    check(click(flow, 0x4b4) == "prefs_race.tbi" && click(flow, 0x57b) == "prefs_controls.tbi", "the tabs");
    shot(flow, "prefs_controls");
    check(click(flow, 0x4bf) == "MainMenu.tbi", "save");
    const funk::KeyBindings back = funk::load_player_keys(game_dir, save_dir, 1);
    check(back.brake == std::vector<int>{'W'} && back.accelerate == std::vector<int>{0x26} &&
              back.fire == std::vector<int>{0x20},
          "control1.ini of the save folder");
    std::filesystem::remove_all(save_dir);
}

// A modifier waits for a second key, which gives a chord, or for its release, which binds it alone; after five
// seconds nothing is bound (BindingCapture::OnInput 0x42a150).
RE_TEST_DATA(controls_page_binds_a_chord) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x83a) == "prefs_controls.tbi", "the controls page");
    constexpr int kShift = 0x10, kControl = 0x11;
    const std::string& brake = session.bindings[0].active_words(DriveControl::kBrake);
    const auto german = [&] { return funk::german_binding_text(brake); };

    press(flow, 0x4c4);
    key_down(flow, kControl);
    key_down(flow, kControl);  // the key repeats
    check(flow.current().wants_all_keys(), "Control waits for more");
    key_down(flow, '1');
    check(!flow.current().wants_all_keys() && brake == "Control 1", "Control 1");
    check(german() == "Strg 1", "German chord: " + german());
    constexpr std::size_t kTrick2 = 10;  // index into kControlNames
    check(session.bindings[0].words[funk::kKeyboardDevice][kTrick2].empty(), "Trick2 had the same chord and loses it");

    press(flow, 0x4c4);
    key_down(flow, kShift);
    flow.key_up('Q');  // another key going up changes nothing
    check(flow.current().wants_all_keys(), "Shift waits");
    flow.key_up(kShift);
    check(!flow.current().wants_all_keys() && brake == "Shift", "Shift alone");

    press(flow, 0x4c4);
    key_down(flow, kControl);
    for (int i = 0; i < 400; ++i) flow.step({});
    check(!flow.current().wants_all_keys() && brake.empty(), "too late, nothing is bound");
}

// The device buttons (OnDeviceButton 0x42ab70): the mouse is saved with its bindings and comes back.
RE_TEST_DATA(controls_page_chooses_the_device) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const std::string save_dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_device").string();
    std::filesystem::remove_all(save_dir);
    funk::StubRaceRunner runner;
    {
        funk::Session session(game_dir, save_dir);
        funk::ui::MenuFlow flow(resources, session, runner);
        flow.start();
        click(flow, 0x83a);
        shot(flow, "controls_keyboard");
        press(flow, 0x4b8);
        const funk::ui::Control* device = flow.current().page().find(0x4c9);
        check(session.bindings[0].device == funk::kMouseDevice, "the mouse is chosen");
        check(device != nullptr && device->frame == device->first_frame + 1, "the picture of the mouse");
        check(session.bindings[1].device == funk::kKeyboardDevice, "player 2 keeps the keyboard");
        for (int i = 0; i < 5; ++i) flow.step({});
        shot(flow, "controls_mouse");
        press(flow, 0x4c5);
        flow.mouse(mouse_at(0, 0, Buttons::kRightPressed));
        flow.mouse(mouse_at(0, 0));
        check(bound(session, 0, DriveControl::kFire) == "button2", "the right button fires");
        check(click(flow, 0x4bf) == "MainMenu.tbi", "save");
    }
    funk::Session session(game_dir, save_dir);
    check(session.bindings[0].device == funk::kMouseDevice && bound(session, 0, DriveControl::kFire) == "button2",
          "the mouse is active again");
    check(funk::german_binding_text(bound(session, 0, DriveControl::kAccelerate)) == "yaxis" &&
              funk::german_binding_text(bound(session, 0, DriveControl::kFire)) == "button2",
          "the names of the original");
    std::filesystem::remove_all(save_dir);
}

// Without a joystick its button gives the keyboard. "Defaults" resets device and bindings, "cancel" takes everything
// back.
RE_TEST_DATA(controls_page_resets_the_device) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::StubRaceRunner runner;
    funk::Session session(game_dir, "");
    session.bindings[0].device = funk::kMouseDevice;
    session.bindings[0].active_words(DriveControl::kFire) = "button2";
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    click(flow, 0x83a);
    press(flow, 0x4b7);
    check(session.bindings[0].device == funk::kKeyboardDevice && bound(session, 0, DriveControl::kAccelerate) == "W",
          "the keyboard with its keys");
    press(flow, 0x4b8);
    press(flow, 0x4b9);
    check(session.bindings[0].device == funk::kKeyboardDevice, "no joystick: the keyboard");
    press(flow, 0x4b8);
    press(flow, 0x4bd);
    for (int i = 0; i < 50 && session.bindings[0].device != funk::kKeyboardDevice; ++i) flow.step({});
    check(session.bindings[0].device == funk::kKeyboardDevice && bound(session, 0, DriveControl::kAccelerate) == "Up" &&
              session.bindings[0].words[funk::kMouseDevice][static_cast<std::size_t>(DriveControl::kFire)] == "button1",
          "the defaults of SetDefaultControls");
    check(click(flow, 0x4be) == "MainMenu.tbi" && session.bindings[0].device == funk::kMouseDevice,
          "cancel takes it all back");
}

// The controls page of player 1 with a joystick that does what the test sets.
struct JoystickPage {
    explicit JoystickPage(const std::string& game_dir) : session(game_dir, "") {
        std::string error;
        check(resources.open(game_dir, error), "open: " + error);
        stick.present = true;
        session.joystick = [this](int index) { return index == 0 ? stick : funk::JoystickState{}; };
        flow.start();
        click(flow, 0x83a);
    }
    std::string words(DriveControl control) const { return bound(session, 0, control); }
    bool switch_hidden() {
        const funk::ui::Control* game_pad = flow.current().page().find(0x4bb);
        return game_pad == nullptr || (game_pad->flags & funk::ui::kFlagHidden) != 0;
    }

    funk::ui::Resources resources;
    funk::Session session;
    funk::JoystickState stick;
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow{resources, session, runner};
};

// The tuning button of the controls page (0x4ba, only with the joystick) opens prefs_tuning.tbi: a click on a slider
// sets it, steering sets both turns, back goes to the controls page, defaults take them back.
RE_TEST_DATA(tuning_page_sets_dead_spot_and_range) {
    JoystickPage page(game_dir);
    const auto hidden = [&] {
        const funk::ui::Control* c = page.flow.current().page().find(0x4ba);
        return c == nullptr || (c->flags & funk::ui::kFlagHidden) != 0;
    };
    check(hidden(), "the keyboard has no tuning");
    check(click(page.flow, 0x4b9) == "prefs_controls.tbi" && !hidden(), "Joystick1 shows the tuning button");
    check(click(page.flow, 0x4ba) == "prefs_tuning.tbi", "the tuning page: " + page.flow.page());
    shot(page.flow, "prefs_tuning");
    const auto at = [&](int id, int quarter) {
        funk::ui::Control* c = page.flow.current().page().find(id);
        check(c != nullptr, "the slider " + std::to_string(id));
        if (c == nullptr) return;
        MouseState m;
        m.x = c->x + c->width * quarter / 4;
        m.y = c->y + c->height / 2;
        m.buttons = 2;
        page.flow.step(m);
        m.buttons = 0;
        page.flow.step(m);
    };
    const funk::Tuning before = page.session.prefs.tuning;
    check(before[0].dead_spot == 10 && before[0].range == 100, "the defaults");
    at(0x643, 1);
    at(0x645, 2);
    at(0x644, 3);
    const funk::Tuning& t = page.session.prefs.tuning;
    check(t[0].dead_spot > 15 && t[0].dead_spot < 35, "accelerate dead spot at a quarter");
    check(t[0].range > 40 && t[0].range < 60, "accelerate range at a half");
    check(t[2].dead_spot > 65 && t[2].dead_spot < 85, "steering dead spot at three quarters");
    check(t[3].dead_spot == t[2].dead_spot, "TurnRight follows TurnLeft");
    check(t[1].dead_spot == 10, "the brake did not move");
    check(click(page.flow, 0x641) == "prefs_controls.tbi", "back");
}

// The joystick button (OnDeviceButton, 0x42ab70) and the capture of an axis (BindingCapture::OnInput, 0x42a150).
RE_TEST_DATA(controls_page_binds_a_joystick_axis) {
    JoystickPage page(game_dir);
    check(page.switch_hidden(), "no GamePad switch with the keyboard");
    press(page.flow, 0x4b9);
    check(page.session.bindings[0].device == funk::kFirstJoystick && !page.switch_hidden(), "Joystick1 and its switch");
    shot(page.flow, "controls_joystick");

    page.stick.axis[2] = -1.0f;  // a lever that rests at its end
    press(page.flow, 0x4c2);
    check(page.flow.current().wants_joystick() && !page.flow.current().wants_all_keys(), "waits for the joystick");
    key_down(page.flow, 'K');
    page.stick.axis[0] = -0.1f;
    page.flow.step({});
    check(page.flow.current().wants_joystick() && page.words(DriveControl::kTurnLeft).empty(),
          "no key, lever or dead zone");
    page.stick.axis[0] = -0.5f;
    page.flow.step({});
    check(!page.flow.current().wants_joystick() && page.words(DriveControl::kTurnLeft) == "xaxis-",
          "the x axis to the left");
}

// Buttons and the hat: a button waits for its release or a second input.
RE_TEST_DATA(controls_page_binds_joystick_buttons) {
    JoystickPage page(game_dir);
    press(page.flow, 0x4b9);
    const auto step = [&page] { page.flow.step({}); };

    press(page.flow, 0x4c4);
    page.stick.buttons = 1u << 2;
    step();
    check(page.flow.current().wants_joystick() && page.words(DriveControl::kBrake) == "button3", "a held button waits");
    page.stick.buttons = 0;
    step();
    check(!page.flow.current().wants_joystick() && page.words(DriveControl::kBrake) == "button3", "released: bound");

    press(page.flow, 0x4c5);
    page.stick.buttons = 1;
    step();
    page.stick.hat = 2;
    step();
    check(!page.flow.current().wants_joystick() && page.words(DriveControl::kFire) == "button1 hat-right", "a chord");

    page.stick.buttons = 0;
    page.stick.hat = 0;
    press(page.flow, 0x4c1);
    for (int i = 0; i < 400; ++i) step();
    check(!page.flow.current().wants_joystick() && page.words(DriveControl::kAccelerate).empty(), "too late");
}

// OnSettingSwitch (0x42ac40): the switch resets the bindings and keeps the joystick.
RE_TEST_DATA(controls_page_game_pad_switch) {
    JoystickPage page(game_dir);
    press(page.flow, 0x4b9);
    press(page.flow, 0x4bb);
    check(page.session.prefs.game_pad == 1 && page.session.bindings[0].device == funk::kFirstJoystick, "on");
    check(page.words(DriveControl::kAccelerate) == "button1" && page.words(DriveControl::kBrake) == "button2" &&
              page.words(DriveControl::kFire) == "button8" && page.words(DriveControl::kTurnLeft) == "xaxis-",
          "the defaults of a game pad");
    for (int i = 0; i < 20; ++i) page.flow.step({});
    shot(page.flow, "controls_game_pad");
    press(page.flow, 0x4bb);
    check(page.session.prefs.game_pad == 0 && page.words(DriveControl::kAccelerate) == "yaxis-" &&
              page.words(DriveControl::kFire) == "button1",
          "off: the defaults of a stick");
}

// BindingCapture::OnInput with the mouse: a movement of more than 10 pixels, a button when it goes up, both together.
RE_TEST_DATA(controls_page_binds_the_mouse) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    session.bindings[0].device = session.bindings[1].device = funk::kMouseDevice;
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    click(flow, 0x83a);
    const auto words = [&](DriveControl control) { return bound(session, 0, control); };

    press(flow, 0x4c1);
    flow.mouse(mouse_at(50, 0, Buttons::kLeftPressed));
    flow.mouse(mouse_at(0, 0, Buttons::kLeftHeld));
    check(flow.current().wants_mouse() && words(DriveControl::kAccelerate) == "button1", "a held button waits");
    flow.mouse(mouse_at(0, 0));
    check(!flow.current().wants_mouse() && words(DriveControl::kAccelerate) == "button1", "its release binds it");
    check(words(DriveControl::kFire).empty() && bound(session, 1, DriveControl::kFire).empty(),
          "it leaves the fire of both players");

    press(flow, 0x4c4);
    key_down(flow, 'K');
    flow.mouse(mouse_at(4, 6));
    flow.mouse(mouse_at(0, 4));
    check(flow.current().wants_mouse() && words(DriveControl::kBrake).empty(), "neither a key nor 10 pixels");
    flow.mouse(mouse_at(0, 1));
    check(!flow.current().wants_mouse() && words(DriveControl::kBrake) == "yaxis+", "11 pixels down");

    press(flow, 0x4c2);
    flow.mouse(mouse_at(0, 0, Buttons::kRightPressed));
    flow.mouse(mouse_at(-20, 3, Buttons::kRightHeld));
    check(words(DriveControl::kTurnLeft) == "button2 xaxis-", "a chord: " + words(DriveControl::kTurnLeft));

    press(flow, 0x4c3);
    for (int i = 0; i < 400; ++i) flow.step({});
    check(!flow.current().wants_mouse() && words(DriveControl::kTurnRight).empty(), "too late, nothing is bound");

    // OnBindingField (0x42aab0) gives no command with the mouse: original mode only shows its bindings
    session.original = true;
    press(flow, 0x4c4);
    check(!flow.current().wants_mouse() && words(DriveControl::kBrake) == "yaxis+", "original mode");
}

// Through the window: the click that opens a field does not bind itself, and the click that is bound presses nothing.
RE_TEST_DATA(controls_page_takes_the_mouse_of_the_window) {
    funk::StubRaceRunner runner;
    funk::ui::MenuScreen screen(game_dir, "", &runner);
    std::string error;
    check(screen.ok(error), "open: " + error);
    funk::Session& session = screen.flow().session();
    session.bindings[0].device = funk::kMouseDevice;
    click(screen.flow(), 0x83a);
    screen.frame(800, 600);
    const auto at = [&](int id, funk::WindowInput input) {
        const funk::ui::Control* c = screen.flow().current().page().find(id);
        if (c != nullptr) screen.to_window(c->x + c->width / 2, c->y + c->height / 2, input.mouse_x, input.mouse_y);
        screen.update(input, 16);
    };
    at(0x4c5, mouse_at(300, 200));  // the way to the field
    at(0x4c5, mouse_at(0, 0, Buttons::kLeftPressed));
    at(0x4c5, mouse_at(30, 0, Buttons::kLeftHeld));  // moved while still down
    at(0x4c5, mouse_at(0, 0));
    check(screen.flow().current().wants_mouse() && bound(session, 0, DriveControl::kFire).empty(), "the field waits");
    at(0x4be, mouse_at(0, 0, Buttons::kLeftPressed));  // over "cancel"
    at(0x4be, mouse_at(0, 0));
    for (int i = 0; i < 60; ++i) at(0x4be, mouse_at(0, 0));
    check(bound(session, 0, DriveControl::kFire) == "button1", "the next click is bound");
    check(screen.flow().page() == "prefs_controls.tbi", "and is no click: " + screen.flow().page());
}

namespace {

void save_four_cup_players(funk::Session& session) {
    for (const char* name : {"Alpha", "Bravo", "Charlie", "Delta"}) {
        funk::PlayerFile p = funk::new_player(name);
        p.won_cup = 1;  // only players with a cup are listed
        p.won_place = 2;
        check(session.players.save(p), std::string("save ") + name);
    }
}

struct Drag {
    int from = 0, to = 0;  // the height of the pointer
    bool leaves_the_picture = false;
};

// Drags the thumb of a scroll bar with the button held; the pointer may leave the picture before the button goes up.
void drag(funk::ui::MenuFlow& flow, const funk::ui::Control& bar, const Drag& way) {
    MouseState at;
    at.x = bar.x + bar.width / 2;
    at.y = way.from;
    flow.step(at);
    at.buttons = 2;
    flow.step(at);
    at.buttons = 8;
    at.x += 100;  // beside the bar: the thumb stays held
    at.y = way.to;
    for (int i = 0; i < 3; ++i) flow.step(at);
    if (way.leaves_the_picture) {
        at.x = at.y = 0;
        at.valid = false;
        for (int i = 0; i < 3; ++i) flow.step(at);
    }
    at.buttons = 0;
    flow.step(at);
}

// The name in the first row of the sign-in list, asked for by "delete player", which is then answered with no.
std::string first_row(funk::ui::MenuFlow& flow, const funk::Session& session) {
    const funk::ui::Control* list = flow.current().page().find(0x2715);
    MouseState at;
    at.x = list->x + list->width / 2;
    at.y = list->y + 12;
    flow.step(at);
    at.buttons = 2;
    flow.step(at);
    at.buttons = 0;
    flow.step(at);
    click(flow, 0x2711);
    const std::string name = session.delete_name;
    click(flow, 0xc1d);
    return name;
}

}  // namespace

// The list of the cup sign-in shows three players; its scroll bar brings the fourth into view.
RE_TEST_DATA(cup_sign_in_list_scrolls) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const std::string save_dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_signin").string();
    std::filesystem::remove_all(save_dir);
    funk::Session session(game_dir, save_dir);
    save_four_cup_players(session);
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x838) == "circ_signin.tbi", "the sign-in: " + flow.page());
    funk::ui::Control* bar = flow.current().page().find(0x2714);
    check(bar != nullptr, "the scroll bar");
    if (bar != nullptr) {
        MouseState down;  // over the arrow, pressed, let go; the arrow runs through its frames and fires
        down.x = bar->x + bar->width / 2;
        down.y = bar->y + bar->height - 5;
        flow.step(down);
        down.buttons = 2;
        flow.step(down);
        down.buttons = 0;
        for (int i = 0; i < 4; ++i) flow.step(down);
    }
    press(flow, 0x2715);  // the middle of the list: the second row shown
    click(flow, 0x2712);
    check(session.profile(1).name == "Charlie", "the second row after one step down: " + session.profile(1).name);
    std::filesystem::remove_all(save_dir);
}

// The thumb of the sign-in list follows the held button to the end and back; outside the picture it stays.
RE_TEST_DATA(cup_sign_in_list_thumb_drags) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const std::string save_dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_drag").string();
    std::filesystem::remove_all(save_dir);
    funk::Session session(game_dir, save_dir);
    save_four_cup_players(session);
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x838) == "circ_signin.tbi", "the sign-in: " + flow.page());
    funk::ui::Control* bar = flow.current().page().find(0x2714);
    check(bar != nullptr, "the scroll bar");
    if (bar == nullptr) return;
    const int count = static_cast<int>(bar->frame_count);
    int tx = 0, ty = 0, tw = 0, th = 0, kx = 0, ky = 0, kw = 0, kh = 0;
    const funk::ui::Anim& anim = *flow.current().page().anim();
    anim.frame_rect(static_cast<unsigned>(static_cast<int>(bar->first_frame) + count), tx, ty, tw, th);
    anim.frame_rect(static_cast<unsigned>(static_cast<int>(bar->first_frame) + 1 + count * 2), kx, ky, kw, kh);
    const int top = bar->origin_y + bar->y + ty;
    shot(flow, "sign_in_before_drag");
    drag(flow, *bar, {top + kh / 2, top + th + 50, true});
    shot(flow, "sign_in_after_drag");
    const std::string last = first_row(flow, session);
    check(last >= "Delta", "dragged to the end, kept outside the picture: " + last);
    bar = flow.current().page().find(0x2714);  // the page came back new, the list at its start
    check(bar != nullptr, "the scroll bar again");
    if (bar == nullptr) return;
    drag(flow, *bar, {top + kh / 2, top + th + 50});
    drag(flow, *bar, {top + th - kh + 1, top - 50});  // the top of the thumb, the arrow below comes first
    const std::string first = first_row(flow, session);
    check(first == "Alpha", "and back to the start: " + first);
    std::filesystem::remove_all(save_dir);
}

// The controls page shows the keys as they are held: the brake bar fills when its key is down.
RE_TEST_DATA(controls_page_shows_held_keys) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    bool brake = false;
    session.control_value = [&](std::size_t player, DriveControl control) {
        return brake && player == 0 && control == DriveControl::kBrake ? 1.0f : 0.0f;
    };
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x83a) == "prefs_controls.tbi", "the controls page");
    funk::ui::Control* bar = flow.current().page().find(0x4c6);
    check(bar != nullptr, "the brake bar");
    if (bar == nullptr) return;
    const auto middle = [&] {
        funk::ui::Canvas canvas(flow.current().width(), flow.current().height());
        flow.current().draw(canvas);
        const int y = bar->y + bar->height / 2;
        const int x = bar->x + bar->width / 2 + ((bar->x + bar->width / 2 + y) & 1);  // a pixel of the stipple
        return static_cast<int>(canvas.at(x, y));
    };
    const int idle = middle();
    brake = true;
    const int held = middle();
    check(idle != held && held == 0xa9,
          "the bar shows the held brake: " + std::to_string(idle) + " " + std::to_string(held));
}

// "Spieler löschen" of the cup sign-in: the question of delete_player.tbi, "no" keeps the player, "yes" removes its
// file from the save folder.
RE_TEST_DATA(cup_sign_in_deletes_a_player) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const std::string save_dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_delete").string();
    std::filesystem::remove_all(save_dir);
    funk::Session session(game_dir, save_dir);
    funk::PlayerFile p;
    p.name = "Alpha";
    p.won_cup = 1;
    p.won_place = 3;
    check(session.players.save(p), "save Alpha");
    const std::string file = save_dir + "/" + funk::player_file_name("Alpha");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x838) == "circ_signin.tbi", "the sign-in");
    const auto first_row = [&] {  // Alpha, sorted before Michael of the game folder
        funk::ui::Control* list = flow.current().page().find(0x2715);
        if (list == nullptr) return;
        MouseState at;
        at.x = list->x + list->width / 2;
        at.y = list->y + 12;
        flow.step(at);
        at.buttons = 2;
        flow.step(at);
        at.buttons = 0;
        flow.step(at);
    };
    first_row();
    click(flow, 0x2711);
    check(flow.current().page().find(0xc1e) != nullptr, "the question");
    click(flow, 0xc1d);
    check(flow.current().page().find(0x2715) != nullptr && std::filesystem::exists(file), "no keeps the player");
    first_row();
    click(flow, 0x2711);
    check(flow.current().page().find(0xc1e) != nullptr, "asked again");
    check(session.delete_name == "Alpha", "asks about Alpha: " + session.delete_name);
    check(click(flow, 0xc1e) == "circ_signin.tbi" && !std::filesystem::exists(file), "yes removes the file");
    std::filesystem::remove_all(save_dir);
}

// The logos before the main menu: sierra.tbi runs its 50 frames at 50 ms, waits three seconds, then tp_anm.tbi does
// the same and the film is asked for; a key skips the rest and goes to the main menu without the film.
RE_TEST_DATA(menu_flow_intro_logos) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::StubRaceRunner runner;
    {
        funk::Session session(game_dir, "");
        funk::ui::MenuFlow flow(resources, session, runner);
        flow.start("sierra.tbi");
        int steps = 0;
        for (; steps < 1000 && flow.page() == "sierra.tbi"; ++steps) flow.step(MouseState{});
        // 50 frames at 50 ms (about 160 steps of 16 ms) and 188 steps of waiting
        check(flow.page() == "tp_anm.tbi" && steps > 300 && steps < 500,
              "sierra.tbi ends after " + std::to_string(steps) + " steps: " + flow.page());
        for (steps = 0; steps < 2000 && flow.page() == "tp_anm.tbi"; ++steps) flow.step(MouseState{});
        check(flow.page() == "MainMenu.tbi" && session.play_intro_film, "then the main menu and the film");
    }
    {
        funk::Session session(game_dir, "");
        funk::ui::MenuFlow flow(resources, session, runner);
        flow.start("sierra.tbi");
        flow.step(MouseState{});
        flow.key(0x20, ' ', false, false);
        flow.step(MouseState{});
        check(flow.page() == "MainMenu.tbi" && !session.play_intro_film,
              "a key skips to the main menu: " + flow.page());
    }
}

// Beenden in the main menu asks with exit_rc.tbi: no goes back to the main menu, yes runs the picture out and quits.
RE_TEST_DATA(menu_flow_quit_asks) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    click(flow, 0x83c);
    check(flow.current().page().find(0x2009) != nullptr && !flow.quit(), "the question");
    for (int i = 0; i < 40; ++i) flow.step(MouseState{});  // the picture runs in
    click(flow, 0x200a);
    check(flow.page() == "MainMenu.tbi" && flow.current().page().find(0x2009) == nullptr && !flow.quit(), "no");
    click(flow, 0x83c);
    click(flow, 0x2009);
    for (int i = 0; i < 60 && !flow.quit(); ++i) flow.step(MouseState{});
    check(flow.quit(), "yes quits");
}

// A dialog sits in the middle of its page, the page stays visible around it, and the pointer reaches it in window
// pixels: exit_rc.tbi over the main menu, "no" clicked where the window shows it.
RE_TEST_DATA(menu_screen_dialog_over_the_page) {
    funk::ui::MenuScreen screen(game_dir, "");
    std::string error;
    check(screen.ok(error), "open: " + error);
    screen.frame(800, 600);
    funk::ui::MenuFlow& flow = screen.flow();
    click(flow, 0x83c);
    check(flow.dialog_open(), "the question is open");
    for (int i = 0; i < 40; ++i) screen.update(funk::WindowInput{}, 16);
    const funk::Image shown = screen.frame(800, 600);
    // the corner of the window is still the main menu, the middle the dialog
    const funk::Image menu_only = [&] {
        funk::ui::Canvas canvas(800, 600);
        flow.page_menu().draw(canvas);
        return canvas.to_image(flow.page_menu().palette());
    }();
    check(shown.pixels[10 * 800 + 10] == menu_only.pixels[10 * 800 + 10], "the page around the dialog");
    check(shown.pixels[300 * 800 + 400] != menu_only.pixels[300 * 800 + 400] ||
              shown.pixels[310 * 800 + 380] != menu_only.pixels[310 * 800 + 380],
          "the dialog in the middle");
    if (const char* folder = std::getenv("FUNKFLITZER_SHEETS"))
        funk::save_bmp(shown, std::string(folder) + "/exit_dialog.bmp");
    funk::ui::Control* no = flow.current().page().find(0x200a);
    check(no != nullptr, "the no button");
    if (no == nullptr) return;
    funk::WindowInput in;
    in.mouse_x = (800 - flow.current().width()) / 2 + no->x + no->width / 2;
    in.mouse_y = (600 - flow.current().height()) / 2 + no->y + no->height / 2;
    screen.update(in, 16);
    in.pressed = true;
    screen.update(in, 16);
    in.pressed = false;
    for (int i = 0; i < 60 && flow.dialog_open(); ++i) screen.update(in, 16);
    check(!flow.dialog_open() && flow.page() == "MainMenu.tbi" && !screen.quit(), "no closes it");
}

// Return presses the default control, Escape the cancel one: Escape in the main menu asks to quit, Escape in the
// question says no, Return in the name page goes on.
RE_TEST_DATA(menu_flow_return_and_escape) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    const auto run = [&flow](int steps) {
        for (int i = 0; i < steps; ++i) flow.step(MouseState{});
    };
    key_down(flow, 0x1b);
    run(10);
    check(flow.dialog_open() && flow.current().page().find(0x2009) != nullptr, "Escape: the question");
    run(30);
    key_down(flow, 0x1b);
    run(10);
    check(!flow.dialog_open() && !flow.quit(), "Escape again: no");
    {  // the pointer over Streckenrennen: Return takes that one, not the default
        funk::ui::Control* c = flow.current().page().find(0x838);
        MouseState over;
        over.x = c ? c->x + c->width / 2 : 0;
        over.y = c ? c->y + c->height / 2 : 0;
        for (int i = 0; i < 3; ++i) flow.step(over);
        key_down(flow, 0x0d);
        for (int i = 0; i < 400 && flow.page() == "MainMenu.tbi"; ++i) flow.step(over);
        check(flow.page() == "circ_signin.tbi", "Return over Streckenrennen: " + flow.page());
        flow.start();
    }
    key_down(flow, 0x0d);  // the first choice, against the computer
    run(400);
    check(flow.page() == "enter_name.tbi", "Return: the first choice: " + flow.page());
    run(60);
    key_down(flow, 0x0d);
    run(400);
    check(flow.page() != "enter_name.tbi", "Return goes on from the name: " + flow.page());
}

// Without "skip intro" the window shows the logos, then Intro.avi in the middle of the screen; a key ends the film and
// the main menu is there.
RE_TEST_DATA(menu_screen_plays_the_intro_film) {
    if (!std::filesystem::exists(game_dir + "/Intro.avi")) return;
    funk::ui::MenuScreen screen(game_dir, "", nullptr, true);
    std::string error;
    check(screen.ok(error), "open: " + error);
    check(screen.flow().page() == "sierra.tbi", "the first logo");
    for (int i = 0; i < 2000 && !screen.film_playing(); ++i) screen.update(funk::WindowInput{}, 16);
    check(screen.film_playing(), "the film after the logos");
    for (int i = 0; i < 125; ++i) screen.update(funk::WindowInput{}, 16);  // two seconds
    const funk::Image shown = screen.frame(800, 600);
    bool black_border = shown.at(40, 300) == 0xFF000000u, picture = false;
    for (int x = 200; x < 600 && !picture; x += 7) picture = shown.at(x, 300) != 0xFF000000u;
    check(black_border && picture, "the film in the middle, black around it");
    if (const char* folder = std::getenv("FUNKFLITZER_SHEETS"))
        funk::save_bmp(shown, std::string(folder) + "/intro_film.bmp");
    funk::WindowInput key;
    key.keys.push_back({0x20, ' ', false, false});
    screen.update(key, 16);
    check(!screen.film_playing() && screen.flow().page() == "MainMenu.tbi", "a key ends it");
}

// Tab and the arrows put the pointer on a control like ShowControl, Return then takes that one; moving the mouse
// takes the pointer back.
RE_TEST_DATA(menu_flow_tab_and_arrows) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    const auto run = [&flow](int steps) {
        for (int i = 0; i < steps; ++i) flow.step(MouseState{});
    };
    run(5);
    key_down(flow, 0x09);  // the first in the order: Gegen den Computer
    run(5);
    funk::ui::Control* vs_computer = flow.current().page().find(0x837);
    check(vs_computer != nullptr && !(vs_computer->flags & funk::ui::kFlagHidden), "Tab shows Gegen den Computer");
    key_down(flow, 0x28);  // down: Streckenrennen
    run(5);
    funk::ui::Control* time_trial = flow.current().page().find(0x838);
    check(time_trial != nullptr && !(time_trial->flags & funk::ui::kFlagHidden), "down shows Streckenrennen");
    key_down(flow, 0x0d);
    run(400);
    check(flow.page() == "circ_signin.tbi", "Return takes it: " + flow.page());
}

// The close box of the window asks over the page that is open; no leaves that page as it was (the list scrolled,
// the name typed), yes quits.
RE_TEST_DATA(menu_flow_close_box_asks) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x837) == "enter_name.tbi", "the name page");
    funk::ui::Menu* page = &flow.current();
    flow.ask_quit();
    check(flow.dialog_open(), "the question");
    for (int i = 0; i < 40; ++i) flow.step(MouseState{});
    click(flow, 0x200a);
    check(!flow.dialog_open() && &flow.current() == page && flow.page() == "enter_name.tbi", "no: the same page");
    flow.ask_quit();
    click(flow, 0x2009);
    for (int i = 0; i < 60 && !flow.quit(); ++i) flow.step(MouseState{});
    check(flow.quit(), "yes quits");
}

namespace {

// Remembers the keys and the side the players have when the race starts.
class KeyRunner : public funk::StubRaceRunner {
public:
    explicit KeyRunner(const funk::Session& session) : session_(session) {}
    funk::RaceResult run(const funk::RaceSetup& setup) override {
        bindings = session_.bindings;
        flip_view = setup.flip_view ? 1 : 0;
        for (std::size_t i = 0; i < names.size() && i < setup.entries.size(); ++i) {
            if (setup.entries[i].human) names[i] = setup.entries[i].name;
        }
        return StubRaceRunner::run(setup);
    }
    std::array<funk::ControlBindings, 2> bindings;
    int flip_view = -1;
    std::array<std::string, 2> names;  // of player 1 and 2

private:
    const funk::Session& session_;
};

// From the main menu against a friend through both garages to the page with the keys.
std::string to_the_keys(funk::ui::MenuFlow& flow) {
    click(flow, 0x839);
    for (int i = 0; i < 2 && flow.page() == "enter_name.tbi"; ++i) click(flow, 0x70c);
    click(flow, 0x9ce);
    for (int seat = 0; seat < 2; ++seat) {
        click(flow, 0xa2f);
        click(flow, seat == 0 ? 0xa8f : 0xa98);
    }
    return flow.page();
}

}  // namespace

// The garage: the button about the cars opens a dialog with a text per car, "Zurück" and Escape lead back.
RE_TEST_DATA(menu_flow_about_the_cars) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start("main_buggy.tbi");
    const std::string garage = flow.page();
    const auto shown = [&flow] {
        int id = 0, count = 0;
        for (const int text : {0x1f46, 0x1f47, 0x1f48, 0x1f49}) {
            const funk::ui::Control* c = flow.current().page().find(text);
            if (c == nullptr || (c->flags & funk::ui::kFlagHidden)) continue;
            id = text;
            ++count;
        }
        return count == 1 ? id : 0;
    };
    press(flow, 0xa30);
    for (int i = 0; i < 20 && !flow.dialog_open(); ++i) flow.step({});
    check(flow.dialog_open() && flow.page() == garage, "the dialog is over the garage");
    if (!flow.dialog_open()) return;
    check(shown() == 0x1f49, "the monster truck comes first");
    shot(flow, "about_veh");
    for (const auto& [button, text] :
         {std::pair<int, int>{0x1f41, 0x1f47}, {0x1f42, 0x1f48}, {0x1f44, 0x1f46}, {0x1f43, 0x1f49}}) {
        press(flow, button);
        for (int i = 0; i < 20 && shown() != text; ++i) flow.step({});
        check(shown() == text, "the text of button " + std::to_string(button));
    }
    press(flow, 0x1f45);
    for (int i = 0; i < 20 && flow.dialog_open(); ++i) flow.step({});
    check(!flow.dialog_open() && flow.page() == garage, "back in the garage");
    press(flow, 0xa30);
    for (int i = 0; i < 20 && !flow.dialog_open(); ++i) flow.step({});
    key_down(flow, 0x1b);
    for (int i = 0; i < 20 && flow.dialog_open(); ++i) flow.step({});
    check(!flow.dialog_open() && flow.page() == garage && !flow.quit(), "Escape leads back too");
}

// Against a friend: the keys chosen before the race are those of the race and are saved, so is the side.
RE_TEST_DATA(menu_flow_keys_before_a_race_of_two) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const std::string save_dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_race_keys").string();
    std::filesystem::remove_all(save_dir);
    funk::Session session(game_dir, save_dir);
    KeyRunner runner(session);
    funk::ui::MenuFlow flow(resources, session, runner);
    int told = 0;
    flow.on_prefs = [&](const funk::Prefs&) { told += flow.races() == 0; };
    flow.start();
    check(to_the_keys(flow) == "race_setup.tbi", "the keys come after the paint shop: " + flow.page());
    if (flow.page() != "race_setup.tbi") return;
    check(flow.races() == 0, "no race yet");

    session.bindings[0].active_words(DriveControl::kFire) = "Q";
    press(flow, 0xc90);  // player 2 fires
    check(flow.current().wants_all_keys() && bound(session, 1, DriveControl::kFire).empty(), "the field waits");
    key_down(flow, 'Q');
    check(bound(session, 1, DriveControl::kFire) == "Q" && bound(session, 0, DriveControl::kFire).empty(),
          "Q changed the player");
    press(flow, 0xc88);  // player 1 accelerates
    key_down(flow, 0x0d);
    check(bound(session, 0, DriveControl::kAccelerate) == "Enter" && flow.page() == "race_setup.tbi",
          "Return is bound");
    press(flow, 0xc83);
    check(session.prefs.flip_view == 0, "player 1 on the left");
    shot(flow, "race_setup");

    check(click(flow, 0xc85) == "race_results.tbi" && flow.races() == 1, "Weiter starts the race: " + flow.page());
    check(told == 1, "the program hears of the keys before the race");
    check(runner.bindings[1].active_words(DriveControl::kFire) == "Q" &&
              runner.bindings[0].active_words(DriveControl::kAccelerate) == "Enter" && runner.flip_view == 0,
          "the race has the keys and the side");
    check(runner.names[0] == session.profile(1).name && runner.names[1] == session.profile(2).name,
          "and knows who is which player");
    check(funk::load_player_keys(game_dir, save_dir, 2).fire == std::vector<int>{'Q'} &&
              funk::Prefs::load(game_dir, save_dir).flip_view == 0,
          "both are saved");
    std::filesystem::remove_all(save_dir);
}

// "Hauptmenü" takes the keys back; in original mode the fields only show the keys.
RE_TEST_DATA(menu_flow_keys_before_a_race_cancel_and_original) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    for (const bool original : {false, true}) {
        funk::Session session(game_dir, "");
        session.original = original;
        funk::StubRaceRunner runner;
        funk::ui::MenuFlow flow(resources, session, runner);
        flow.start();
        check(to_the_keys(flow) == "race_setup.tbi", "the page: " + flow.page());
        if (flow.page() != "race_setup.tbi") return;
        const std::string before = bound(session, 0, DriveControl::kBrake);
        press(flow, 0xc8a);
        check(flow.current().wants_all_keys() != original, original ? "only shown" : "waits for a key");
        key_down(flow, 'P');
        check((bound(session, 0, DriveControl::kBrake) == "P") != original, "the brake");
        check(click(flow, 0xc86) == "MainMenu.tbi" && flow.races() == 0, "the main menu");
        check(bound(session, 0, DriveControl::kBrake) == before, "the keys are as before");
    }
}
