#pragma once
// The simulation behind the menus: the field of a RaceSetup as SimOptions, the places of a finished race as the
// RaceResult the results screen shows, and a runner that plays a race without a window (tests, unattended runs).
#include <cstdint>
#include <string>

#include "flow/race_setup.h"
#include "sim/race_sim.h"

namespace funk::sim {

// The options of a race of the menus: the entries in their order, the human first (ShowTrackSelection puts the
// players before the computer cars).
SimOptions options_for(const RaceSetup& setup, const std::string& game_dir, std::uint32_t seed, bool autopilot);

// The order of the race: by place (View::m_unk0x1c) when it was finished, by the running order when it was left.
RaceResult result_of(const RaceSim& race, bool finished);

// Plays the race at once, the human car driven by the computer driver; at most `max_steps` logic steps.
class SimRaceRunner : public RaceRunner {
public:
    explicit SimRaceRunner(std::string game_dir, std::uint32_t seed = 0x00dc046e, int max_steps = 60000);
    RaceResult run(const RaceSetup& setup) override;
    std::string error;  // why the last race could not start

private:
    std::string game_dir_;
    std::uint32_t seed_;
    int max_steps_;
};

}  // namespace funk::sim
