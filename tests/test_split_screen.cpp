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
