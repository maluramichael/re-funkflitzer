// The interface pages (.tba, .tbi), the controls and the main menu.
#include <cstdlib>

#include "data/tbanim.h"
#include "data/tbpage.h"
#include "data/volume.h"
#include "flow/session.h"
#include "gfx/image.h"
#include "re/test.h"
#include "ui/canvas.h"
#include "ui/enter_name.h"
#include "ui/main_menu.h"
#include "ui/scroll_bar.h"
#include "ui/shot.h"

using re::test::check;

namespace {

// FNV-1a over the pixels, to hold a picture without keeping the picture
std::uint64_t hash(const std::vector<std::uint8_t>& pixels) {
    std::uint64_t h = 1469598103934665603ull;
    for (const std::uint8_t p : pixels) h = (h ^ p) * 1099511628211ull;
    return h;
}

bool ends_with(const std::string& s, const char* tail) {
    const std::string t = tail;
    return s.size() >= t.size() && s.compare(s.size() - t.size(), t.size(), t) == 0;
}

}  // namespace

RE_TEST_DATA(all_pages_and_animations_read) {
    funk::Volume volume;
    check(volume.load(game_dir + "/RCRacers.tbv"), "RCRacers.tbv: " + volume.error());
    std::size_t pages = 0;
    std::size_t anims = 0;
    for (std::size_t i = 0; i < volume.count(); ++i) {
        const std::string& name = volume.name(i);
        std::string error;
        if (ends_with(name, ".tbi")) {
            funk::PageData page;
            check(funk::read_page(volume.data(i), page, error), name + ": " + error);
            ++pages;
        } else if (ends_with(name, ".tba")) {
            funk::AnimData anim;
            check(funk::read_anim(volume.data(i), anim, error), name + ": " + error);
            ++anims;
        }
    }
    check(pages > 20 && anims > 20, "pages " + std::to_string(pages) + ", animations " + std::to_string(anims));
}

// The picture of the original's menu buffer, taken from the running game (tools/menucmp.py): the animated controls
// stand at the frames the original showed at that moment.
RE_TEST_DATA(main_menu_matches_the_original) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::ui::Canvas canvas(1, 1);
    funk::Palette palette{};
    error = funk::ui::render_menu(resources, "MainMenu.tbi:2110=0,2111=34,2112=28", canvas, palette);
    check(error.empty(), error);
    check(canvas.width == 800 && canvas.height == 600, "800x600");
    check(hash(canvas.pixels) == 0x790fb82668a99481ull,
          "pixels differ from the original: " + std::to_string(hash(canvas.pixels)));
}

RE_TEST_DATA(main_menu_choice_opens_the_gate_then_goes_on) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::ui::MainMenu menu(resources);
    check(menu.ok(), menu.error());
    funk::ui::MouseState nowhere;
    nowhere.valid = false;
    menu.step(nowhere);
    check(menu.page().find(funk::ui::MainMenu::kVsComputer)->flags & funk::ui::kFlagHidden,
          "choices hide without the mouse");
    // over "Gegen den Computer": it shows
    funk::ui::Control* choice = menu.page().find(funk::ui::MainMenu::kVsComputer);
    funk::ui::MouseState over;
    over.x = choice->x + 5;
    over.y = choice->y + 5;
    menu.step(over);
    check(!(choice->flags & funk::ui::kFlagHidden), "shows with the mouse over it");
    check(menu.take_request().go == funk::ui::Go::kNone, "no request yet");
    // press and release
    over.buttons = 2;
    menu.step(over);
    over.buttons = 0;
    funk::ui::Request request;
    for (int i = 0; i < 40 && request.go == funk::ui::Go::kNone; ++i) {
        menu.step(over);
        request = menu.take_request();
    }
    check(request.go == funk::ui::Go::kStartGame && request.a == 0 && request.b == 1,
          "the gate opened and the choice follows");
}

// The name page as the original showed it with the player "Michael" in the seat (the first frames of the dial's needle,
// which swings on in the original, are the ones compared).
RE_TEST_DATA(enter_name_matches_the_original) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::ui::Canvas canvas(1, 1);
    funk::Palette palette{};
    error = funk::ui::render_menu(resources, "enter_name.tbi:steps=80", canvas, palette);
    check(error.empty(), error);
    check(canvas.width == 611 && canvas.height == 248, "611x248");
    check(hash(canvas.pixels) == 0x1cac73318a93b880ull,
          "pixels differ from the original: " + std::to_string(hash(canvas.pixels)));
}

RE_TEST_DATA(enter_name_types_and_takes_the_name) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::Session session(game_dir, "");
    session.human_count = 1;
    funk::ui::EnterName menu(resources, session);
    check(menu.ok(), menu.error());
    check(menu.edit().text == "Michael", "the player of the seat");
    funk::ui::MouseState nowhere;
    nowhere.valid = false;
    for (int i = 0; i < 20; ++i) menu.step(nowhere);
    // click into the field, empty it, type
    funk::ui::Control* field = menu.page().find(0x711);
    funk::ui::MouseState click;
    click.x = field->x + 60;
    click.y = field->y + 30;
    click.buttons = 2;
    menu.step(click);
    click.buttons = 4;
    menu.step(click);
    menu.key(0x23, 0, false, false);  // End
    for (int i = 0; i < 8; ++i) menu.key(0x08, 0, false, false);
    for (const char c : std::string("Zoe")) menu.key(0, c, false, false);
    check(menu.edit().text == "Zoe", "typed: " + menu.edit().text);
    for (const char c : std::string("abcdefghijklmnop")) menu.key(0, c, false, false);
    check(menu.edit().text.size() == 10, "ten characters at most");
}

// The track page with the first track chosen, as the original showed it (title, difficulty and description in the
// green box come from the track script).
RE_TEST_DATA(track_select_matches_the_original) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::ui::Canvas canvas(1, 1);
    funk::Palette palette{};
    error = funk::ui::render_menu(resources, "track_select.tbi:steps=10", canvas, palette);
    check(error.empty(), error);
    check(hash(canvas.pixels) == 0x4310d530d1eaa68aull,
          "pixels differ from the original: " + std::to_string(hash(canvas.pixels)));
}

// The scroll bar of the results (heat_results.tbi, 0x771): the arrows move by one, the track by a page, the value
// stays in its range, and the list is told.
RE_TEST_DATA(scroll_bar_arrows_and_track) {
    funk::ui::Resources resources;
    std::string error;
    check(resources.open(game_dir, error), "open: " + error);
    funk::ui::Page page(resources, "heat_results.tbi");
    funk::ui::Control* bar = page.find(0x771);
    check(bar != nullptr, "the scroll bar");
    if (bar == nullptr) return;
    int value = 30;  // beyond the end: clamped
    int told = 0;
    funk::ui::attach_scroll_bar(page, 0x771, {0, 0x13, 5}, value, [&] { ++told; });
    check(value == 0x13, "clamped to the range");
    const auto press = [&](int x, int y) {  // over it, pressed, let go, and a few steps for the frames of the part
        funk::ui::MouseState m;
        m.x = x;
        m.y = y;
        page.step(m);
        m.buttons = 2;
        page.step(m);
        m.buttons = 0;
        for (int i = 0; i < 4; ++i) page.step(m);
    };
    const int mid = bar->x + bar->width / 2;
    press(mid, bar->y + 5);  // the arrow up
    check(value == 0x12 && told == 1, "up by one: " + std::to_string(value));
    press(mid, bar->y + 40);  // the track above the thumb near the end
    check(value == 0x12 - 5 && told == 2, "a page up: " + std::to_string(value));
    press(mid, bar->y + bar->height - 5);  // the arrow down
    check(value == 0x12 - 4, "down by one: " + std::to_string(value));
    // held: once at once, again after 500 ms, then every 125 ms (2 s: 1 + 1 + 12)
    funk::ui::MouseState held;
    held.x = mid;
    held.y = bar->y + bar->height - 5;
    page.step(held);
    held.buttons = 2;
    for (int i = 0; i < 2000 / 16; ++i) page.step(held);
    check(value == 0x13, "held down: to the end of the range: " + std::to_string(value));
    held.buttons = 0;
    for (int i = 0; i < 4; ++i) page.step(held);
    // the thumb, at the end of the track now, dragged to the top
    const int count = static_cast<int>(bar->frame_count);
    int tx = 0, ty = 0, tw = 0, th = 0, kx = 0, ky = 0, kw = 0, kh = 0;
    page.anim()->frame_rect(static_cast<unsigned>(static_cast<int>(bar->first_frame) + count), tx, ty, tw, th);
    page.anim()->frame_rect(static_cast<unsigned>(static_cast<int>(bar->first_frame) + 1 + count * 2), kx, ky, kw, kh);
    funk::ui::MouseState drag;
    drag.x = mid;
    drag.y = bar->origin_y + bar->y + ty + th - kh + 1;  // the top of the thumb (the arrow below comes first)
    page.step(drag);
    drag.buttons = 2;
    page.step(drag);
    page.step(drag);
    drag.y = bar->origin_y + bar->y + ty + 1;  // the top of the track (over the arrow, the arrow takes the press)
    page.step(drag);
    page.step(drag);
    check(value == 0, "the thumb dragged to the top: " + std::to_string(value));
    drag.buttons = 0;
    page.step(drag);
    if (const char* folder = std::getenv("FUNKFLITZER_SHEETS")) {  // a picture of the bar for looking at it
        funk::ui::Canvas canvas(page.width(), page.height());
        page.draw(canvas);
        check(funk::save_bmp(canvas.to_image(*resources.palette("heat_results.pal")),
                             std::string(folder) + "/scroll_bar.bmp"),
              "write scroll_bar.bmp");
    }
}

// DrawRect with SetMode(8) fills, without it draws the frame; mode 4 (a passive control) puts only the pixels where
// x + y is odd (FillPixels and BlitPixels with the parity (x + y) & 1 of the clipped corner).
RE_TEST(canvas_fill_frame_and_stipple) {
    funk::ui::Canvas canvas(6, 4);
    canvas.fill_rect(0, 0, 6, 4, 5);
    check(canvas.at(0, 0) == 5 && canvas.at(5, 3) == 5, "filled");
    canvas.clear(0);
    canvas.frame_rect(1, 1, 4, 3, 7);
    check(canvas.at(1, 1) == 7 && canvas.at(4, 3) == 7 && canvas.at(2, 2) == 0, "the frame, the inside stays");
    canvas.clear(0);
    canvas.mode |= funk::ui::kStipple;
    canvas.fill_rect(0, 0, 6, 4, 9);
    check(canvas.at(0, 0) == 0 && canvas.at(1, 0) == 9 && canvas.at(0, 1) == 9 && canvas.at(1, 1) == 0,
          "stippled where x + y is odd");
    funk::IndexedImage dot;
    dot.width = 2;
    dot.height = 1;
    dot.pixels = {3, 3};
    canvas.clear(0);
    canvas.draw_image(dot, 2, 1);
    check(canvas.at(2, 1) == 3 && canvas.at(3, 1) == 0, "pictures too");
}
