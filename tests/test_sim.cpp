// The race simulation on FROGPOND: one computer buggy from the start line over the first waypoints and into lap 1.
#include <cmath>

#include "re/test.h"
#include "sim/race_sim.h"
#include "sim/random.h"

using re::test::check;

namespace {

bool near(const funk::Vec3& a, float x, float y, float z, float tolerance) {
    return std::fabs(a.x - x) < tolerance && std::fabs(a.y - y) < tolerance && std::fabs(a.z - z) < tolerance;
}

// logic steps until the clock of the race shows `time`
void run_until_race_time(funk::sim::RaceSim& sim, int time) {
    while (sim.race_time < static_cast<std::uint32_t>(time)) sim.step();
}

}  // namespace

RE_TEST_DATA(sim_computer_buggy_drives_the_course) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.seed = 0x00dc046e;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    check(sim.vehicles.size() == 1, "one computer vehicle");
    funk::sim::Vehicle& car = sim.vehicles[0];

    // the start: the buggy stands on the line with the matrix the track gives it
    check(near(car.position, -58.7871017f, -79.0934525f, 1.96640587f, 1e-4f), "start position");
    check(car.waypoint == 0 && car.lap == 0, "start at waypoint 0 of lap 0");

    // step 700 of the trace of the original: the start sign is through, the buggy has driven a good 25 units. The
    // simulation computes like the original (x87 rounding points), so the position is the same to the bit.
    while (sim.frames < 699) sim.step();
    check(near(car.position, -42.045269f, -60.578682f, 1.913885f, 1e-6f),
          "position at frame 700, got " + std::to_string(car.position.x) + "," + std::to_string(car.position.y) + "," +
              std::to_string(car.position.z));

    // the course: heading for waypoint 9 after 700 steps of racing, lap 1 after the line at about step 1045
    run_until_race_time(sim, 700);
    check(car.waypoint == 9, "waypoint 9 at race time 700, got " + std::to_string(car.waypoint));
    run_until_race_time(sim, 1100);
    check(car.lap == 1, "lap 1 at race time 1100, got " + std::to_string(car.lap));
    check(car.waypoint == 0, "waypoint 0 at race time 1100, got " + std::to_string(car.waypoint));
}

// The script of FROGPOND throws the buggy up at step 4025 of a trace of the original: a task sets the velocity and the
// spin of the vehicle that touched a part of the pond. The trace started the race with another random state than the
// first one, the values are the ones the original wrote (velocity and spin go through Target::SetValue as thousandths
// and degrees). The task takes its numbers from the same random stream as the vehicles, so the state must match too.
RE_TEST_DATA(sim_track_script_sets_the_values_of_the_vehicle) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.seed = 0x40e40d55;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    funk::sim::Vehicle& car = sim.vehicles[0];

    // the record of step 4025 holds the state after the vehicles of frame 4024 and the script of frame 4025
    while (sim.frames < 4023) sim.step();
    check(near(car.velocity, -0.121476516f, -0.845327437f, -0.232291192f, 1e-6f), "velocity before the script");
    sim.step();
    check(near(car.position, 58.4667091f, -40.3514709f, 10.4113617f, 1e-6f), "position at step 4025");
    check(car.velocity.x == -0.121476516f && car.velocity.y == -0.845327437f && car.velocity.z == 0.282000005f,
          "velocity after the script: z " + std::to_string(car.velocity.z));
    check(car.spin.x == 0.209439516f && car.spin.y == 0.0f && car.spin.z == -0.104719758f,
          "spin after the script: " + std::to_string(car.spin.x) + "," + std::to_string(car.spin.z));
    check(sim.random.state == 0x28e55589, "random state at step 4025");
    sim.step();
    check(car.velocity.z == 0.256033927f, "velocity at step 4026: z " + std::to_string(car.velocity.z));
}

RE_TEST(sim_random_steps_back) {
    funk::sim::Random r(0x40e40d55u);
    for (int i = 0; i < 100000; i++) {
        const std::uint32_t before = r.state;
        r.step();
        check(funk::sim::Random::back(r.state) == before, "back undoes a step");
        if (funk::sim::Random::back(r.state) != before) break;
    }
}
