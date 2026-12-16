// The turning car models of the menu pages (VehicleDisplay, src/menus/vdraw.cpp): one car drawn into its box, the
// results page with a car next to every place, the cup sign-in with the cars of the selected player.
#include <cstdlib>
#include <filesystem>

#include "flow/race_setup.h"
#include "gfx/image.h"
#include "gfx/vehicle_display.h"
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

// The page without its overlay, the way the 8-bit canvas shows it.
funk::Image page_only(funk::ui::MenuFlow& flow) {
    funk::ui::Canvas canvas(flow.current().width(), flow.current().height());
    flow.current().draw(canvas);
    return canvas.to_image(flow.current().palette());
}

// How many pixels of the box (100 x 100 around x, y) differ between two pictures of the same size.
int differing(const funk::Image& a, const funk::Image& b, int x, int y) {
    int count = 0;
    for (int py = y - 50; py < y + 50; ++py) {
        for (int px = x - 50; px < x + 50; ++px) {
            if (py < 0 || px < 0 || py >= a.height || px >= a.width) continue;
            if (a.at(px, py) != b.at(px, py)) ++count;
        }
    }
    return count;
}

void save(const funk::Image& image, const std::string& name) {
    const char* folder = std::getenv("FUNKFLITZER_SHEETS");
    if (folder == nullptr) return;
    check(funk::save_bmp(image, std::string(folder) + "/" + name + ".bmp"), "write " + name);
}

}  // namespace

RE_TEST_DATA(vehicle_display_draws_a_turning_car) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const funk::ResBlock* block = resources.block("results.rbx");
    check(block != nullptr, "results.rbx");
    if (block == nullptr) return;
    const auto finder = [&resources](const std::string& name) { return resources.find(name); };
    funk::VehicleDisplay display;
    check(display.open(*block, finder), "vehicle.plx");
    check(display.load(0, 2, 1, false), "the monster truck in its first colour");
    check(display.load(1, 0, 3, true), "a computer buggy takes the lettered model, or the plain one");
    check(!display.load(0, 7, 1, false), "no car 7");

    const funk::VehicleSprite first = display.draw(0);
    check(!first.empty, "the model lands in the box");
    constexpr int last = funk::VehicleSprite::kSize - 1;
    for (const int corner : {0, last, last * funk::VehicleSprite::kSize, last * funk::VehicleSprite::kSize + last}) {
        check((first.image.pixels[static_cast<std::size_t>(corner)] >> 24) == 0, "the corners stay untouched");
    }
    int covered = 0;
    for (const std::uint32_t p : first.image.pixels) covered += (p >> 24) != 0;
    check(covered > 300 && covered < 8000, "the car covers part of the box: " + std::to_string(covered));
    // the car sits around the middle of the box (its centre of gravity, not the pivot of the model)
    long sum_x = 0, sum_y = 0;
    for (std::size_t i = 0; i < first.image.pixels.size(); ++i) {
        if ((first.image.pixels[i] >> 24) == 0) continue;
        sum_x += static_cast<long>(i % funk::VehicleSprite::kSize);
        sum_y += static_cast<long>(i / funk::VehicleSprite::kSize);
    }
    check(std::abs(sum_x / covered - 50) < 12 && std::abs(sum_y / covered - 50) < 12,
          "the car is in the middle of the box: " + std::to_string(sum_x / covered) + ", " +
              std::to_string(sum_y / covered));

    // one step later the car has turned
    check(display.draw(0).image.pixels == first.image.pixels, "drawing again without a step changes nothing");
    display.advance(30);  // less than 50 ms: the page is not drawn again yet
    check(display.draw(0).image.pixels == first.image.pixels, "no turn before 50 ms");
    display.advance(20);  // 50 ms
    const funk::VehicleSprite second = display.draw(0);
    check(second.image.pixels != first.image.pixels, "the car turns with a step");
    check(display.draw(1).image.pixels != second.image.pixels, "another car looks different");

    // a full turn is 60 times 50 ms: the car looks as it did
    display.advance(50 * 59);
    const funk::VehicleSprite round = display.draw(0);
    int differ = 0;
    for (std::size_t i = 0; i < round.image.pixels.size(); ++i)
        differ += round.image.pixels[i] != first.image.pixels[i];
    check(differ < 40, "after 3 s the car is back where it was: " + std::to_string(differ));

    // composed: only the covered pixels change
    funk::Image page(300, 200, 0xff102030u);
    funk::VehicleDisplay::compose(page, first, 150, 100);
    check(page.at(100, 50) == 0xff102030u && page.at(199, 149) == 0xff102030u, "the corners of the box stay");
    int on_page = 0;
    for (int y = 50; y < 150; ++y) {
        for (int x = 100; x < 200; ++x) on_page += page.at(x, y) != 0xff102030u;
    }
    check(on_page == covered, "exactly the covered pixels are on the page");
    funk::VehicleDisplay::compose(page, first, 10, 10);  // half outside of the page: clipped, no harm
    if (std::getenv("FUNKFLITZER_SHEETS") != nullptr) {
        funk::Image sheet(400, 220, 0xff304860u);
        funk::VehicleDisplay turning;
        check(turning.open(*block, finder) && turning.load(0, 1, 2, false), "the stadium truck");
        for (int i = 0; i < 4; ++i) {
            funk::VehicleDisplay::compose(sheet, turning.draw(0), 60 + i * 95, 60);
            for (int s = 0; s < 5; ++s) turning.turn();
        }
        for (int car = 0; car < 4; ++car) {
            check(turning.load(0, car, 1 + car, false), "car " + std::to_string(car));
            funk::VehicleDisplay::compose(sheet, turning.draw(0), 60 + car * 95, 160);
        }
        save(sheet, "vehicle_display");
    }
}

RE_TEST_DATA(race_results_page_shows_a_car_per_place) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    session.random.seed(1);
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x837) == "enter_name.tbi", "Gegen den Computer asks for the name");
    check(click(flow, 0x70c) == "track_select.tbi", "taking the name goes to the tracks");
    click(flow, 0x9c6);
    click(flow, 0x9ce);
    click(flow, 0xa2f);
    check(click(flow, 0xa98) == "race_results.tbi", "the race ran");
    check(session.result.order.size() == 4, "four places");

    const funk::Image before = funk::ui::flow_picture(flow);
    const funk::Image plain = page_only(flow);
    check(before.width == plain.width && before.height == plain.height, "the same page");
    for (int place = 0; place < 4; ++place) {
        const int y = 0x10a + place * 0x34 + 0x1a;
        check(differing(before, plain, 0x84, y) > 300, "a car next to place " + std::to_string(place + 1));
        check(before.at(0x84 - 50, y - 50) == plain.at(0x84 - 50, y - 50), "the corner of the box is the page");
    }
    save(before, "race_results_cars");
    // the page turns the cars once per 50 ms: four steps of 16 ms always do, one step may not
    for (int i = 0; i < 4; ++i) flow.step(MouseState{});
    const funk::Image after = funk::ui::flow_picture(flow);
    for (int place = 0; place < 4; ++place) {
        check(differing(before, after, 0x84, 0x10a + place * 0x34 + 0x1a) > 0,
              "the car of place " + std::to_string(place + 1) + " has turned");
    }
    save(after, "race_results_cars_next");
    // 30 steps of 16 ms are 9 or 10 turns: neither the same picture nor a different place
    const funk::Image later = [&] {
        for (int i = 0; i < 30; ++i) flow.step(MouseState{});
        return funk::ui::flow_picture(flow);
    }();
    check(differing(after, later, 0x84, 0x10a + 0x1a) > 0, "the car keeps turning");
}

RE_TEST_DATA(cup_sign_in_shows_the_cars_of_the_selected_player) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    const std::string save_dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_signin_cars").string();
    std::filesystem::remove_all(save_dir);
    funk::Session session(game_dir, save_dir);
    funk::PlayerFile p;
    p.name = "Alpha";
    p.colors = {1, 2, 3, 4};
    p.levels = {{{1, 2, 3}, {4, 0, 1}, {2, 2, 2}, {0, 3, 4}}};
    p.cup.active = true;
    funk::CupPlayer driver;
    driver.name = "Alpha";
    driver.car = 2;  // the stadium truck: its frame is drawn
    p.cup.players.push_back(driver);
    check(session.players.save(p), "save Alpha");
    check(session.players.save(funk::new_player("Michael")), "the player of the seat has no cup");
    funk::StubRaceRunner runner;
    funk::ui::MenuFlow flow(resources, session, runner);
    flow.start();
    check(click(flow, 0x838) == "circ_signin.tbi", "the sign-in");
    funk::ui::Control* stats = flow.current().page().find(0x2718);
    check(stats != nullptr, "the control of the cars");
    if (stats == nullptr) return;
    const auto car_x = [&](int n) { return stats->x + stats->width / 5 * (n + 1); };

    // the player of the seat has no cup: no cars
    const funk::Image none = funk::ui::flow_picture(flow);
    const funk::Image plain = page_only(flow);
    for (int n = 0; n < 4; ++n) check(differing(none, plain, car_x(n), 0xe8) == 0, "no cup, no car");

    // the first row of the list is Alpha
    funk::ui::Control* list = flow.current().page().find(0x2715);
    check(list != nullptr, "the list");
    if (list == nullptr) return;
    MouseState at;
    at.x = list->x + list->width / 2;
    at.y = list->y + 12;
    flow.step(at);
    at.buttons = 2;
    flow.step(at);
    at.buttons = 0;
    flow.step(at);
    const funk::Image first = funk::ui::flow_picture(flow);
    const funk::Image page = page_only(flow);
    for (int n = 0; n < 4; ++n) {
        check(differing(first, page, car_x(n), 0xe8) > 300, "a car at place " + std::to_string(n + 1));
        check(first.at(car_x(n) - 50, 0xe8 - 50) == page.at(car_x(n) - 50, 0xe8 - 50), "the page around the car");
    }
    // the cup car has a frame and every car its levels: the 8-bit page differs from the page of the player without
    check(differing(page, none, car_x(0), 0x100) > 100, "the levels are drawn under the cars");
    save(first, "cup_sign_in_cars");
    for (int i = 0; i < 4; ++i) flow.step(MouseState{});  // 64 ms: at least one turn
    const funk::Image next = funk::ui::flow_picture(flow);
    for (int n = 0; n < 4; ++n) check(differing(first, next, car_x(n), 0xe8) > 0, "the car turned");
    save(next, "cup_sign_in_cars_next");
    std::filesystem::remove_all(save_dir);
}
