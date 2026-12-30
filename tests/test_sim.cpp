// The race simulation on FROGPOND: one computer buggy from the start line over the first waypoints and into lap 1.
#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <sstream>

#include "flow/tracks.h"
#include "re/test.h"
#include "sim/race_sim.h"
#include "sim/random.h"
#include "sim/sim_dump.h"
#include "sim/x87.h"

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

// The results of rotation, turn and slerp weights down to the last bit, with the x87 the values of the original.
#if defined(_M_IX86)
RE_TEST(sim_x87_routines_keep_their_bits) {
    float m[9];
    funk::sim::x87::rotation_xyz(0.3f, -1.1f, 2.5f, m);
    const std::uint32_t rotation[9] = {0xbe52b6fc, 0x3ef70537, 0xbf125db3, 0xbf43eebf, 0x3f59f58b,
                                       0x3e974e6d, 0x3f4b513e, 0xbeda1902, 0x3eddde56};
    std::uint32_t bits[9];
    std::memcpy(bits, m, sizeof bits);
    check(std::memcmp(bits, rotation, sizeof bits) == 0, "rotation_xyz");

    float r[9] = {1.0f, 0.25f, -0.5f, 0.75f, 0.0f, 0.0f, 0.125f, -2.0f, 1.0f};
    funk::sim::x87::rotate_z(0.7f, r);
    const std::uint32_t turned[9] = {0x3f1a91d6, 0x3f55dea0, 0xbf5d96f0, 0x3e80c799, 0x00000000,
                                     0x00000000, 0x3fb1283e, 0xbfb97dfc, 0x3f800000};
    std::memcpy(bits, r, sizeof bits);
    check(std::memcmp(bits, turned, sizeof bits) == 0, "rotate_z");

    double s[2];
    funk::sim::x87::slerp_scales(0.6, 0.3f, -1.0f, &s[0], &s[1]);
    const std::uint64_t scales[2] = {0x3fe82dd2e1a7758eULL, 0xbfd5f819e9f09377ULL};
    std::uint64_t wide[2];
    std::memcpy(wide, s, sizeof wide);
    check(std::memcmp(wide, scales, sizeof wide) == 0, "slerp_scales");
}
#endif

// AddPickup of the script of FROGPOND puts nine boxes on the track; their positions and types are the ones of the
// pickups block of a trace of the original (x and y in thousandths from the script, z one above the ground).
RE_TEST_DATA(sim_script_puts_the_pickups_on_the_track) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);

    const int types[9] = {2, 2, 4, 1, 7, 4, 7, 1, 5};
    const float x[9] = {-23.117f, -24.233f, 43.89f, 76.454f, 48.127f, -95.859f, -115.737f, -78.538f, -139.959f};
    int count = 0;
    for (const funk::sim::Pickup& p : sim.pickups.items) {
        if (!p.type) continue;
        check(count < 9 && p.type == types[count], "type of box " + std::to_string(count));
        if (count < 9) check(std::fabs(p.position.x - x[count]) < 1e-3f, "x of box " + std::to_string(count));
        check(p.time == 0, "a new box is ready");
        count++;
    }
    check(count == 9, "nine boxes, got " + std::to_string(count));
    check(
        sim.pickups.items[0].position.z == 2.7476558f || std::fabs(sim.pickups.items[0].position.z - 2.74766f) < 1e-4f,
        "box 0 lies one above the ground");
}

// A vehicle with an oil can in its slot uses it as soon as the pickup is fired: the computer driver fires oil while
// it swerves (|unk0x474| > 0.5), here the flag is set by hand. The can lies behind the vehicle, one step later it
// has become a splash (UpdateOil state 2 to 3) and the slot is empty.
RE_TEST_DATA(sim_pickup_slot_starts_a_weapon) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.seed = 0x40e40d55;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    funk::sim::Vehicle& car = sim.vehicles[0];
    while (sim.frames < 500) sim.step();

    car.pickup.fill(4);
    car.pickup.use(sim, car, true);
    check(car.pickup.type == 0, "the slot is empty after use");
    int used = 0;
    for (const funk::sim::Weapon& w : sim.weapons.items) {
        if (w.type == 4) {
            used++;
            check(w.vehicle == 0 && w.state == 2 && w.timer == -1, "oil starts at state 2");
        }
    }
    check(used == 1, "one oil weapon");
    sim.step();
    check(sim.weapons.items[0].state == 3, "the oil is a splash after one step");
}

// A computer car of an easy race goes around a human car in its way (part of Think, 0x00420570), one of a normal race
// drives on to its waypoint.
RE_TEST_DATA(sim_easy_computer_goes_around_a_human) {
    for (const bool normal : {false, true}) {
        funk::sim::SimOptions options;
        options.game_dir = game_dir;
        options.laps = 1;
        options.drivers.resize(2);
        options.drivers[0] = {"Player", true};
        options.drivers[1] = {"Homer", false};
        for (funk::sim::SimDriver& driver : options.drivers) driver.normal = normal;
        funk::sim::RaceSim sim;
        std::string error;
        check(sim.load(options, error), "load: " + error);
        while (!sim.running) sim.step();

        funk::sim::Vehicle& human = sim.vehicles[0];
        funk::sim::Vehicle& computer = sim.vehicles[1];
        float throttle = 0;
        float wheel = 0;
        bool fire = false;
        human.position.z += 100.0f;  // out of the way
        computer.think(&throttle, &wheel, &fire);
        const funk::Vec3 waypoint = computer.aim;
        // 10 units ahead on the straight line to the waypoint
        const float x = waypoint.x - computer.position.x;
        const float y = waypoint.y - computer.position.y;
        const float part = 10.0f / std::hypot(x, y);
        human.position = {computer.position.x + x * part, computer.position.y + y * part, computer.position.z};
        computer.think(&throttle, &wheel, &fire);
        const float beside = std::hypot(computer.aim.x - human.position.x, computer.aim.y - human.position.y);
        if (normal) {
            check(near(computer.aim, waypoint.x, waypoint.y, waypoint.z, 1e-6f), "the aim stays");
        } else {
            check(std::fabs(beside - 3.6f) < 1e-2f, "3.6 beside the human, got " + std::to_string(beside));
        }
    }
}

// Every track loads and its script runs the first seconds of the race without a fault (BACKYARD.cs has a code table at
// an odd byte, which the original reads through a pointer).
RE_TEST_DATA(sim_every_track_loads_and_runs_its_script) {
    const funk::TrackList tracks(game_dir);
    check(tracks.all().size() == 8, "eight tracks");
    for (const funk::TrackInfo& track : tracks.all()) {
        funk::sim::SimOptions options;
        options.game_dir = game_dir;
        options.track = track.name;
        funk::sim::RaceSim sim;
        std::string error;
        const bool loaded = sim.load(options, error);
        check(loaded, track.name + ": " + error);
        if (!loaded) continue;
        while (sim.frames < 300 && !sim.script.faulted()) sim.step();
        check(!sim.script.faulted(), track.name + " script: " + sim.script.fault());
    }
}

// A change of engine/sim must not change the race on any track unnoticed; the recordings of the original cover only
// two. The hashes belong to the 32 bit MSVC build, where the x87 routines run (sim/x87.cpp). Take new ones only when
// the change of the simulation is wanted: the failing case prints them.
RE_TEST_DATA(sim_every_track_keeps_its_state) {
    const std::map<std::string, std::uint64_t> expected{
        {"FROGPOND", 0x5b26ef6a97cefa25u}, {"UNDERCON", 0x3cc8e452d65109bau}, {"HILLBILLY", 0xd8ce22dedc97a80bu},
        {"BACKYARD", 0x54d9f286908b8bf0u}, {"EXTREME", 0x07654cf8f8fea590u},  {"MINIGOLF", 0x954e42766cf684d3u},
        {"HAUNTED", 0x05b71a6454e65fd7u},  {"ULTIMATE", 0x7cdbbfafcb57f0aeu},
    };
    const funk::TrackList tracks(game_dir);
    check(tracks.all().size() == 8, "eight tracks");
    for (const funk::TrackInfo& track : tracks.all()) {
        // given here because load() takes them from [Prefs] of the game's ini otherwise, which the game rewrites
        funk::sim::SimOptions options;
        options.game_dir = game_dir;
        options.track = track.name;
        options.seed = 0x00dc046e;
        options.vehicle_count = 4;
        options.laps = 1;
        options.race_type = 0;
        options.power_ups = 1;
        const auto hash_of_run = [&] {
            funk::sim::RaceSim sim;
            std::string error;
            check(sim.load(options, error), track.name + ": " + error);
            for (int i = 0; i < 2000; ++i) sim.step();
            std::ostringstream record;
            funk::sim::write_record(record, sim, false);
            std::uint64_t hash = 0xcbf29ce484222325u;  // FNV-1a
            for (const char c : record.str()) hash = (hash ^ static_cast<unsigned char>(c)) * 0x100000001b3u;
            return std::make_pair(hash, sim.physics_mode);
        };
        const auto [hash, physics_mode] = hash_of_run();
        char text[64];
        std::snprintf(text, sizeof text, "{\"%s\", 0x%016" PRIx64 "u},", track.name.c_str(), hash);
#if defined(_M_IX86) && defined(_MSC_VER) && !defined(__clang__)
        if (physics_mode != 1) {
            std::printf("%s: physicsMode %d in the ini, not compared\n", track.name.c_str(), physics_mode);
            continue;
        }
        const auto found = expected.find(track.name);
        check(found != expected.end() && found->second == hash, std::string("state ") + text);
#else
        std::printf("not the 32 bit MSVC build, only two runs compared: %s\n", text);
        check(hash_of_run().first == hash, track.name + ": two runs differ");
#endif
    }
}
