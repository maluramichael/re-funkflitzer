// A race of two humans: one half of the picture per player (sim/race_picture, sim/race_hud).
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "flow/race_setup.h"
#include "gfx/hud.h"
#include "re/test.h"
#include "sim/race_hud.h"
#include "sim/race_picture.h"
#include "sim/race_runner.h"
#include "sim/race_sim.h"
#include "world/track.h"

using re::test::check;

namespace {

constexpr int kWidth = 800, kHeight = 600;

// Two humans and two computer cars, all of them steered by the computer driver. Player 2 stands first on the grid,
// player 1 last.
struct FriendRace {
    funk::sim::RaceSim sim;
    funk::Track track;
    std::string error;

    explicit FriendRace(const std::string& game_dir) {
        funk::RaceSetup setup;
        setup.kind = funk::RaceKind::Friend;
        setup.track = "FROGPOND";
        const int grid[4] = {3, 0, 1, 2};
        for (const char* name : {"One", "Two", "Servo", "Ace"}) {
            funk::RacerEntry entry;
            entry.name = name;
            entry.human = setup.entries.size() < 2;
            entry.grid = grid[setup.entries.size()];
            setup.entries.push_back(entry);
        }
        if (sim.load(funk::sim::options_for(setup, game_dir, 0x00dc046e, true), error))
            funk::load_track(game_dir + "/Data", setup.track, track, error);
    }
};

// Without the upper third, where the start sign lies over both halves.
std::vector<std::uint8_t> columns(const funk::Surface& picture, int left, int right) {
    std::vector<std::uint8_t> out;
    for (int y = picture.height / 3; y < picture.height; ++y) {
        for (int x = left; x < right; ++x) out.push_back(picture.at(x, y));
    }
    return out;
}

// Pixels that differ between two pictures in the columns from `left` to `right`, in the rows of the status text.
int changed_at_top(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b, int left, int right) {
    int changed = 0;
    for (int y = 0; y < 50; ++y) {
        for (int x = left; x < right; ++x) {
            const std::size_t at = static_cast<std::size_t>(y) * kWidth + static_cast<std::size_t>(x);
            changed += a[at] != b[at];
        }
    }
    return changed;
}

}  // namespace

// Both cars stay inside their own half, and flip_view swaps the halves (SelectView 0x00412f20).
RE_TEST_DATA(split_screen_follows_both_players) {
    FriendRace race(game_dir);
    check(race.error.empty(), "load: " + race.error);
    if (!race.error.empty()) return;
    check(race.sim.players() == std::vector<int>({0, 1}), "player 1 comes first, wherever the car stands");

    funk::sim::RacePicture right(race.sim, race.track, game_dir + "/Data", kWidth, kHeight);
    funk::sim::RacePicture left(race.sim, race.track, game_dir + "/Data", kWidth, kHeight);
    check(right.flip_view, "player 1 on the right by default");
    left.flip_view = false;
    right.show_map = left.show_map = false;
    right.settle();
    left.settle();
    for (int step = 0; step < 300; ++step) {
        race.sim.step();
        right.follow();
        left.follow();
    }

    for (const auto* picture : {&right, &left}) {
        const auto parts = picture->parts();
        check(parts.size() == 2, "two views");
        if (parts.size() != 2) return;
        const bool flipped = picture == &right;
        check(parts[0].vehicle == 0 && parts[1].vehicle == 1, "the first view is that of player 1");
        check(parts[0].left == (flipped ? kWidth / 2 : 0) && parts[1].left == (flipped ? 0 : kWidth / 2), "the sides");
        for (std::size_t view = 0; view < parts.size(); ++view) {
            const auto tags = picture->name_tags(view);
            const auto own = std::find_if(tags.begin(), tags.end(),
                                          [&](const auto& tag) { return tag.vehicle == parts[view].vehicle; });
            check(own != tags.end() && own->x > 0 && own->x < parts[view].width && own->y > 0 && own->y < kHeight,
                  "the car of view " + std::to_string(view) + " is in its half");
            const auto& car = race.sim.vehicles[static_cast<std::size_t>(parts[view].vehicle)];
            check(picture->loudness(car.position) > 0, "and is heard");
        }
    }

    const funk::Surface flipped = right.render();
    const funk::Surface straight = left.render();
    const int middle = kWidth / 2;
    // two columns of the line between the halves lie on each side
    check(columns(flipped, middle + 2, kWidth - 2) == columns(straight, 2, middle - 2), "player 1, both sides");
    check(columns(flipped, 2, middle - 2) == columns(straight, middle + 2, kWidth - 2), "player 2, both sides");
    check(columns(flipped, 2, middle - 2) != columns(flipped, middle + 2, kWidth - 2), "two different views");
}

// The status text of each player is at the outer edge of the half, nothing is written over the line in the middle.
RE_TEST_DATA(split_screen_texts_of_both_players) {
    FriendRace race(game_dir);
    check(race.error.empty(), "load: " + race.error);
    if (!race.error.empty()) return;
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
    funk::sim::RacePicture picture(race.sim, race.track, game_dir + "/Data", kWidth, kHeight);
    picture.settle();
    for (int step = 0; step < 300; ++step) {
        race.sim.step();
        picture.follow();
    }
    const std::vector<std::uint8_t> without = picture.render().pixels;
    std::vector<std::uint8_t> with = without;
    funk::sim::draw_race_texts(with, race.track.palette, fonts, race.sim, picture, true);
    check(changed_at_top(with, without, 0, 150) > 100, "player 2 at the left edge");
    check(changed_at_top(with, without, kWidth - 150, kWidth) > 100, "player 1 at the right edge");
    check(changed_at_top(with, without, kWidth / 2 - 60, kWidth / 2 + 60) > 100, "the time in the middle");
    int over_the_line = 0;
    for (int y = 60; y < kHeight; ++y) {
        for (int x = kWidth / 2 - 2; x < kWidth / 2 + 2; ++x) {
            const std::size_t at = static_cast<std::size_t>(y) * kWidth + static_cast<std::size_t>(x);
            over_the_line += with[at] != without[at];
        }
    }
    check(over_the_line == 0, "the line stays free of names");
}

// One human among computer cars has the whole picture, whatever flip_view says. Only the status text changes its edge:
// at the right by default, at the left without flip_view (DrawStatus 0x00421df0).
RE_TEST_DATA(split_screen_only_for_two_humans) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.vehicle_count = 4;
    options.human = true;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    funk::Track track;
    check(funk::load_track(game_dir + "/Data", sim.track_name, track, error), "track: " + error);
    funk::sim::RacePicture picture(sim, track, game_dir + "/Data", kWidth, kHeight);
    picture.settle();
    const auto parts = picture.parts();
    check(!picture.is_split() && parts.size() == 1 && parts[0].left == 0 && parts[0].width == kWidth, "one view");
    const std::vector<std::uint8_t> before = picture.render().pixels;
    funk::HudFonts fonts;
    check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
    for (const bool flip : {true, false}) {
        picture.flip_view = flip;
        std::vector<std::uint8_t> with = picture.render().pixels;
        check(with == before, "the same picture on both settings");
        funk::sim::draw_race_texts(with, track.palette, fonts, sim, picture, false);
        const int left = changed_at_top(with, before, 0, 150);
        const int right = changed_at_top(with, before, kWidth - 150, kWidth);
        check(flip ? right > 100 && left == 0 : left > 100 && right == 0,
              "the status text: " + std::to_string(left) + " left, " + std::to_string(right) + " right");
    }
}

namespace {

constexpr int kIconSize = 32;

// Pixels that differ between two pictures in the box of `size` pixels at (left, top).
int changed_in_box(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b, int left, int top,
                   int size) {
    int changed = 0;
    for (int y = top; y < top + size; ++y) {
        for (int x = left; x < left + size; ++x) {
            const std::size_t at = static_cast<std::size_t>(y) * kWidth + static_cast<std::size_t>(x);
            changed += a[at] != b[at];
        }
    }
    return changed;
}

int changed_pixels(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b) {
    int changed = 0;
    for (std::size_t i = 0; i < a.size(); ++i) changed += a[i] != b[i];
    return changed;
}

}  // namespace

// The carried weapon stands beside the name of its driver, on the side of the middle of the view, with the number of
// shots in its corner from two on (DrawStatus 0x00421df0). Both players, on both sides.
RE_TEST_DATA(split_screen_shows_the_carried_weapon) {
    FriendRace race(game_dir);
    check(race.error.empty(), "load: " + race.error);
    if (!race.error.empty()) return;
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
    funk::sim::RacePicture picture(race.sim, race.track, game_dir + "/Data", kWidth, kHeight);
    picture.settle();
    for (const bool flip : {true, false}) {
        picture.flip_view = flip;
        const std::vector<std::uint8_t> race_only = picture.render().pixels;
        const auto texts = [&] {
            std::vector<std::uint8_t> pixels = race_only;
            funk::sim::draw_race_texts(pixels, race.track.palette, fonts, race.sim, picture, false);
            return pixels;
        };
        for (const funk::sim::ViewPart& part : picture.parts()) {
            funk::sim::Vehicle& car = race.sim.vehicles[static_cast<std::size_t>(part.vehicle)];
            const std::string where = car.view_name + (part.text_right ? " right" : " left");
            const int name = funk::text_width(fonts.name, car.view_name);
            const int left = part.left + (part.text_right ? part.width - 5 - name - 37 : name + 10);
            car.pickup.type = 0;
            car.pickup.count = 3;  // a leftover: an empty slot has no number either
            const std::vector<std::uint8_t> empty = texts();
            check(changed_in_box(empty, race_only, left, 10, 11) == 0, where + ": nothing without a pickup");
            for (int type = 1; type < 8; ++type) {
                car.pickup.fill(type);
                const std::vector<std::uint8_t> one = texts();
                const int inside = changed_in_box(one, empty, left, 10, kIconSize);
                check(inside > 300 && inside == changed_pixels(one, empty),
                      where + ": icon " + std::to_string(type) + " changes " + std::to_string(inside) + " pixels of " +
                          std::to_string(changed_pixels(one, empty)));
                car.pickup.count = 2;
                const std::vector<std::uint8_t> two = texts();
                car.pickup.count = 3;
                const std::vector<std::uint8_t> three = texts();
                const int box = changed_in_box(two, one, left, 10, 11);
                check(box > 20, where + ": the box of the number, " + std::to_string(box));
                check(changed_in_box(three, two, left, 10, 14) > 2, where + ": 2 and 3 look different");
            }
            car.pickup = {};
        }
    }
}

// The icon runs through the pictures of its set with Pickups::frame, in the colours of the track, and the 32-bit
// picture shows the same as the one of palette indices.
RE_TEST_DATA(carried_weapon_icon_is_animated_and_keeps_its_colours) {
    FriendRace race(game_dir);
    check(race.error.empty(), "load: " + race.error);
    if (!race.error.empty()) return;
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "fonts: " + error);
    funk::sim::RacePicture picture(race.sim, race.track, game_dir + "/Data", kWidth, kHeight);
    picture.settle();
    funk::sim::Vehicle& car = race.sim.vehicles[0];
    check(picture.pickup_icon(car).pixels.empty(), "an empty slot has no icon");

    funk::ResBlock block;
    check(block.load(game_dir + "/Data/" + race.sim.track_name + ".rbx"), "archive: " + block.error());
    for (int type = 1; type < 8; ++type) {
        car.pickup.fill(type);
        const std::string name = std::string(funk::sim::kPickupNames[type]) + "I.bmx";
        const int count = funk::frame_count(block.find(name));
        check(count > 0, name + " is in the archive of the track");
        race.sim.pickups.frame = 0;
        const auto first = picture.pickup_icon(car).pixels;
        race.sim.pickups.frame = count;
        check(picture.pickup_icon(car).pixels == first, name + " starts again after its last picture");
        bool moves = count == 1;
        for (int i = 1; i < count; ++i) {
            race.sim.pickups.frame = i;
            moves = moves || picture.pickup_icon(car).pixels != first;
        }
        check(moves, name + " is animated");
    }

    car.pickup.count = 3;
    std::vector<std::uint8_t> indexed = picture.render().pixels;
    funk::Image image(kWidth, kHeight, 0);
    funk::sim::draw_race_texts(image, fonts, race.sim, picture, false);
    funk::sim::draw_race_texts(indexed, race.track.palette, fonts, race.sim, picture, false);
    const funk::Image icon = picture.pickup_icon(car);
    const int left = kWidth - 5 - funk::text_width(fonts.name, car.view_name) - 37;
    int wrong = 0;
    for (int y = 12; y < kIconSize; ++y) {  // below the box of the number
        for (int x = 0; x < kIconSize; ++x) {
            const std::uint32_t color = icon.at(x, y);
            if ((color >> 24) == 0) continue;
            const std::size_t at = static_cast<std::size_t>(y + 10) * kWidth + static_cast<std::size_t>(left + x);
            wrong += image.pixels[at] != color || (race.track.palette[indexed[at]] | 0xFF000000u) != color;
        }
    }
    check(wrong == 0, "pixels in another colour: " + std::to_string(wrong));
}
