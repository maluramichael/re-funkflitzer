// The race simulation on FROGPOND: one computer buggy from the start line over the first waypoints and into lap 1.
#include <cmath>

#include "re/test.h"
#include "sim/race_sim.h"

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
