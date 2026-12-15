// The sounds of a race: the commands the simulation writes, and that writing them changes nothing in the race.
#include <algorithm>
#include <sstream>

#include "re/test.h"
#include "sim/race_sim.h"
#include "sim/sim_dump.h"

using funk::audio::SoundCommand;
using re::test::check;

namespace {

// the number of commands of a kind for a sound
int count(const funk::audio::SoundCommands& commands, SoundCommand::Kind kind, int sound) {
    return static_cast<int>(std::count_if(commands.begin(), commands.end(),
                                          [&](const SoundCommand& c) { return c.kind == kind && c.sound == sound; }));
}

}  // namespace

RE_TEST_DATA(sim_sound_start_sign_and_engines) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.human = true;
    options.autopilot = true;
    options.vehicle_count = 2;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    sim.sound.enabled = true;

    sim.step();
    const funk::audio::SoundCommands first = sim.sound.take();
    check(!first.empty() && first[0].kind == SoundCommand::Kind::start && first[0].sound == 0xc84,
          "the first step: ACHTUNG");
    check(count(first, SoundCommand::Kind::update, 0xbd9) == 1 && count(first, SoundCommand::Kind::update, 0xbda) == 1,
          "the two engine loops are updated every step");
    // FROGPOND has a sound of its own (3507) that the script keeps playing
    check(count(first, SoundCommand::Kind::update, 3507) == 1, "the track sound is kept up");
    for (const SoundCommand& c : first) {
        if (c.sound == 0xbda)
            check(c.volume == 0 && c.loop && c.has_params, "the working engine is silent at the start");
        if (c.sound == 0xbd9) check(c.volume == 75 && c.loop, "the standing engine at 75 percent");
    }

    funk::audio::SoundCommands all;
    while (sim.frames < 368 + 90 * 3 + 5) {
        sim.step();
        for (const SoundCommand& c : sim.sound.take()) all.push_back(c);
    }
    const auto start = SoundCommand::Kind::start;
    check(count(all, start, 0xc81) == 1 && count(all, start, 0xc82) == 1 && count(all, start, 0xc83) == 1,
          "the three lines of the start sign");
    check(count(all, start, 0xbba) == 1 && sim.running, "and the start tone with the green light");
    check(count(all, start, 0xc84) == 0, "ACHTUNG was the first step only");
    const auto at = [&](int sound) {
        return std::find_if(all.begin(), all.end(), [&](const SoundCommand& c) { return c.sound == sound; }) -
               all.begin();
    };
    check(at(0xc81) < at(0xc82) && at(0xc82) < at(0xc83) && at(0xc83) < at(0xbba), "in order");
}

// The sound is only a list: the race with and without it is the same race.
RE_TEST_DATA(sim_sound_changes_nothing) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.human = true;
    options.autopilot = true;
    options.vehicle_count = 3;
    funk::sim::RaceSim quiet;
    funk::sim::RaceSim loud;
    std::string error;
    check(quiet.load(options, error), "load: " + error);
    check(loud.load(options, error), "load: " + error);
    loud.sound.enabled = true;
    loud.sound.loudness = [](float x, float, float) { return x < 0.0f ? 30 : 100; };

    bool same = true;
    std::size_t commands = 0;
    bool revved = false;
    bool over = false;
    for (int i = 0; i < 2600 && same; i++) {
        quiet.step();
        loud.step();
        for (const SoundCommand& c : loud.sound.take()) {
            commands++;
            if (c.sound == 0xbda && c.volume > 0) revved = true;
            if (c.sound == 0xbda && c.volume > 100) over = true;
        }
        if (i % 20 == 0) {
            std::ostringstream a, b;
            funk::sim::write_record(a, quiet, true);
            funk::sim::write_record(b, loud, true);
            same = a.str() == b.str();
        }
    }
    check(same, "the state of every 20th step is the same");
    check(quiet.random.state == loud.random.state && quiet.race_time == loud.race_time,
          "the random state and the clock");
    check(commands > 2600, "and the sound was written");
    check(revved && !over, "the engine loop gets loud while the vehicles drive, never above 100");
}
