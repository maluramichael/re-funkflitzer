// The turning pictures above the view of a vehicle: the lap, the place at the finish, the arrow to the next waypoint
// (sim/vehicle_picture, Vehicle::m_picture).
#include <string>
#include <vector>

#include "flow/race_setup.h"
#include "re/test.h"
#include "sim/race_picture.h"
#include "sim/race_runner.h"
#include "sim/race_sim.h"
#include "world/track.h"

using re::test::check;

namespace {

constexpr int kWidth = 800, kHeight = 600;

// Player 1 is vehicle 0, player 2 vehicle 1; `autopilot`: the computer driver steers them, else they stand still.
struct PictureRace {
    funk::sim::RaceSim sim;
    funk::Track track;
    std::string error;

    PictureRace(const std::string& game_dir, int humans, int laps, bool autopilot) {
        funk::RaceSetup setup;
        setup.kind = humans == 2 ? funk::RaceKind::Friend : funk::RaceKind::Single;
        setup.track = "FROGPOND";
        setup.laps = laps;
        for (int i = 0; i < humans + 1; ++i) {
            funk::RacerEntry entry;
            entry.name = i < humans ? "Player " + std::to_string(i + 1) : "Servo";
            entry.human = i < humans;
            entry.seat = i < humans ? i : 0;
            setup.entries.push_back(entry);
        }
        funk::sim::SimOptions options = funk::sim::options_for(setup, game_dir, 0x00dc046e, autopilot);
        options.race_type = 0;
        if (sim.load(options, error)) funk::load_track(game_dir + "/Data", setup.track, track, error);
        check(error.empty(), "load: " + error);
    }

    funk::sim::SimModel& picture(int vehicle) {
        return sim.picture_of(sim.vehicles[static_cast<std::size_t>(vehicle)]);
    }

    // Steps until vehicle 0 shows the model `name`; false after `limit` steps.
    bool run_to(const std::string& name, int limit) {
        for (int i = 0; i < limit; ++i) {
            sim.step();
            if (picture(0).model == name) return true;
        }
        return false;
    }
};

// Pixels of the half of `view` that the picture model of `vehicle` changes.
int changed_by_picture(PictureRace& race, funk::sim::RacePicture& view, int vehicle, const funk::sim::ViewPart& part) {
    const funk::Surface with = view.render();
    const funk::sim::SimModel shown = race.picture(vehicle);
    race.picture(vehicle).clear();
    const funk::Surface without = view.render();
    race.picture(vehicle) = shown;
    int changed = 0;
    for (int y = 0; y < kHeight; ++y) {
        for (int x = part.left; x < part.left + part.width; ++x) changed += with.at(x, y) != without.at(x, y);
    }
    return changed;
}

}  // namespace

// CountLap (0x0041e2b0) and Finish (0x0041deb0): "lap_02", then "lap_fin", then the place, which stays.
RE_TEST_DATA(vehicle_picture_laps_and_finish) {
    PictureRace race(game_dir, 1, 3, true);
    if (!race.error.empty()) return;
    check(!race.picture(0).has_model(), "no picture at the start");
    const char* const textures[2] = {"lap_02", "lap_fin"};
    for (const char* texture : textures) {
        check(race.run_to("lap", 12000), std::string("a new lap: ") + texture);
        check(race.picture(0).texture == texture, "texture " + race.picture(0).texture);
        check((race.picture(0).flags & 0xe) == 0xe, "fixed to the view, hidden for the others");
        // 41 poses, one every fourth step; a lap counted by the physics moves on in the same step
        int steps = 0;
        while (race.picture(0).has_model() && steps < 400) {
            race.sim.step();
            ++steps;
        }
        check(steps >= 160 && steps <= 164, "gone after " + std::to_string(steps) + " steps");
    }
    check(race.run_to("finish", 12000), "the finish");
    const char* const places[4] = {"first", "second", "third", "forth"};
    check(race.picture(0).texture == places[race.sim.vehicles[0].view_rank - 1], "the place");
    for (int i = 0; i < 400; ++i) race.sim.step();
    check(race.picture(0).model == "finish" && race.picture(0).pose_frame >= 0x13, "the place stays and turns on");
}

// OnStep (0x0041e9f0): a human car that reaches no waypoint for 180 steps gets the arrow, and loses it at the next one.
RE_TEST_DATA(vehicle_picture_arrow) {
    PictureRace race(game_dir, 1, 3, false);
    if (!race.error.empty()) return;
    while (!race.sim.running) race.sim.step();
    const auto start = race.sim.frames;
    check(race.run_to("arrow", 400), "the arrow of a car that stands still");
    check(race.sim.frames - start >= 179 && race.sim.frames - start <= 182,
          "after " + std::to_string(race.sim.frames - start) + " steps");
    const funk::sim::Vehicle& car = race.sim.vehicles[0];
    const funk::sim::SimModel& arrow = race.picture(0);
    check((arrow.flags & 4) == 0, "it stands in the world");
    const float dx = arrow.position.x - car.position.x, dy = arrow.position.y - car.position.y;
    const funk::sim::Vec3 next = race.sim.route.get_point(car.waypoint, 0.0f);
    check(dx * dx + dy * dy > 15.9f && dx * dx + dy * dy < 16.1f, "4 from the car");
    check(dx * (next.x - car.position.x) + dy * (next.y - car.position.y) > 0, "on the side of the waypoint");
    check(!race.picture(1).has_model(), "a computer car has none");

    funk::sim::RacePicture view(race.sim, race.track, game_dir + "/Data", kWidth, kHeight);
    view.settle();
    check(changed_by_picture(race, view, 0, view.parts()[0]) > 100, "it is drawn");

    const int waypoint_part = race.sim.route.points[static_cast<std::size_t>(car.waypoint)];
    race.sim.vehicles[0].enter_part(waypoint_part);
    check(!race.picture(0).has_model(), "gone at the waypoint");
}

// Vehicles::Prepare (0x00421ac0): the picture is only in the view of its own player.
RE_TEST_DATA(vehicle_picture_only_in_the_own_half) {
    PictureRace race(game_dir, 2, 3, true);
    if (!race.error.empty()) return;
    funk::sim::RacePicture view(race.sim, race.track, game_dir + "/Data", kWidth, kHeight);
    const std::vector<funk::sim::ViewPart> parts = view.parts();
    check(parts.size() == 2 && parts[0].vehicle == 0 && parts[1].vehicle == 1, "two views");
    if (parts.size() != 2) return;
    for (int i = 0; i < 100; ++i) race.sim.step();
    view.settle();
    for (int vehicle = 0; vehicle < 2; ++vehicle) {
        race.sim.vehicles[static_cast<std::size_t>(vehicle)].show_picture("finish", "first");
        race.picture(vehicle).pose_frame = 0x13;
        const std::size_t own = static_cast<std::size_t>(vehicle);
        check(changed_by_picture(race, view, vehicle, parts[own]) > 1000, "drawn in the own half");
        check(changed_by_picture(race, view, vehicle, parts[1 - own]) == 0, "not in the other");
    }
}

// Vehicles::OnStep (0x00422df0): the start sign needs ten poses of four steps to come up, then it stands still.
RE_TEST_DATA(start_sign_comes_up_in_forty_steps) {
    PictureRace race(game_dir, 1, 3, false);
    if (!race.error.empty()) return;
    funk::sim::RacePicture view(race.sim, race.track, game_dir + "/Data", kWidth, kHeight);
    view.settle();
    // the upper part of the view: nothing but the sign moves there before the start
    const auto after = [&](int steps) {
        for (int i = 0; i < steps; ++i) {
            race.sim.step();
            view.follow();
        }
        std::vector<std::uint8_t> pixels = view.render().pixels;
        pixels.resize(static_cast<std::size_t>(kWidth) * 200);
        return pixels;
    };
    while (race.sim.sign_no < 1) after(1);
    after(33);
    const std::vector<std::uint8_t> rising = after(1), up = after(8), still = after(20);
    check(race.sim.sign_no == 1, "still the first sign");
    check(rising != up, "after 34 steps it still rises");
    check(up == still, "after 42 it stands");
}
