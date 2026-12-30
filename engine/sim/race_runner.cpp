#include "sim/race_runner.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace funk::sim {

SimOptions options_for(const RaceSetup& setup, const std::string& game_dir, std::uint32_t seed, bool autopilot) {
    SimOptions options;
    options.game_dir = game_dir;
    options.track = setup.track;
    options.seed = seed;
    options.laps = setup.laps;
    options.race_type = setup.fixed_laps ? 0 : 1;
    options.power_ups = setup.power_ups ? 1 : 0;
    options.game_pad = setup.game_pad ? 1 : 0;
    options.mode = setup.demo ? kDemoMode : setup.kind == RaceKind::Cup ? 1 : (setup.kind == RaceKind::Friend ? 2 : 0);
    options.autopilot = autopilot;
    options.drivers.reserve(setup.entries.size());
    for (const RacerEntry& entry : setup.entries) {
        SimDriver driver;
        driver.name = entry.name;
        driver.human = entry.human && !setup.demo;
        driver.grid = entry.grid;
        driver.type = entry.vehicle - 1;
        driver.paint = entry.paint;
        driver.normal = !setup.easy;
        driver.levels = {entry.tires, entry.shocks, entry.motor};
        options.drivers.push_back(driver);
    }
    return options;
}

RaceResult result_of(const RaceSim& race, bool finished) {
    RaceResult result;
    result.finished = finished;
    std::vector<const Vehicle*> field;
    field.reserve(race.vehicles.size());
    for (const Vehicle& v : race.vehicles) field.push_back(&v);
    std::stable_sort(field.begin(), field.end(), [finished](const Vehicle* a, const Vehicle* b) {
        return finished ? a->view_rank < b->view_rank : a->rank < b->rank;
    });
    result.order.reserve(field.size());
    for (const Vehicle* v : field) {
        RacerResult r;
        r.entry = v->index;
        r.laps_done = static_cast<int>(finished ? v->view_laps : v->lap);
        r.time = static_cast<std::uint32_t>(finished ? v->view_time : race.race_time);
        result.order.push_back(r);
    }
    return result;
}

SimRaceRunner::SimRaceRunner(std::string game_dir, std::uint32_t seed, int max_steps)
    : game_dir_(std::move(game_dir)), seed_(seed), max_steps_(max_steps) {}

RaceResult SimRaceRunner::run(const RaceSetup& setup) {
    RaceSim race;
    error.clear();
    if (!race.load(options_for(setup, game_dir_, seed_, true), error)) return {};
    for (int i = 0; i < max_steps_ && !race.is_over(); i++) race.step();
    return result_of(race, race.is_over());
}

}  // namespace funk::sim
