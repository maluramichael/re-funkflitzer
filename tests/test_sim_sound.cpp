// The sounds of a race: the commands the simulation writes, and that writing them changes nothing in the race.
#include <algorithm>
#include <set>
#include <sstream>
#include <string>

#include "re/test.h"
#include "sim/blend.h"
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

// Vehicles::OnStep: the next sign waits for the announcer (IsSoundStarted), not only for its 90 frames.
RE_TEST_DATA(sim_sound_start_sign_waits_for_the_announcer) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    sim.sound.enabled = true;
    bool done = false;
    sim.sound.announcer_done = [&done] { return done; };
    for (int i = 0; i < 300; i++) sim.step();
    check(sim.sign_no == -1 && !sim.running, "no sign while the announcer speaks");
    done = true;
    sim.step();
    check(sim.sign_no == 0, "ACHTUNG once it is done");
    for (int i = 0; i < 89; i++) sim.step();
    check(sim.sign_no == 0, "and then 90 frames to the next sign");
    sim.step();
    check(sim.sign_no == 1, "the next sign");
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

// Every weapon and box says what the original says, and the drawing has what it needs.
RE_TEST_DATA(sim_weapons_are_heard_and_leave_something_to_draw) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.human = true;
    options.autopilot = true;
    options.vehicle_count = 4;
    funk::sim::RaceSim race;
    std::string error;
    check(race.load(options, error), "load: " + error);
    race.sound.enabled = true;

    std::set<int> started;
    bool trail = false;
    bool arcs = false;
    bool dust = false;
    for (int i = 0; i < 2600; i++) {
        // rocket, bomb, turbo, oil, bubble, octopus, one after another on the human car
        constexpr int kTypes[6] = {2, 3, 1, 4, 5, 7};
        if (i >= 600 && i < 2400 && i % 300 == 0) check(race.weapons.use(race, 0, kTypes[(i - 600) / 300]), "used");
        race.step();
        for (const SoundCommand& c : race.sound.take()) {
            if (c.kind != SoundCommand::Kind::stop) started.insert(c.sound);
        }
        for (const auto& w : race.weapons.items) trail = trail || (w.type == 2 && (w.trail.visible & 0xfe) != 0);
        arcs = arcs || !race.weapons.arcs.empty();
        for (const auto& v : race.vehicles) dust = dust || (v.trails[0].visible & 0xfe) != 0;
    }
    for (int sound : {0xbc9, 0xbca, 0xbcb, 0xbcd, 0xbce})
        check(started.count(sound) != 0, "sound " + std::to_string(sound));
    check(started.count(0xbcf) + started.count(0xbd0) > 0, "the octopus hums");
    check(trail, "the rocket has a trail");
    check(arcs, "the octopus has arcs");
    check(dust, "the rear wheels throw dust");
}

// A picture between two steps shows the poses in between and leaves the race as it was.
RE_TEST_DATA(sim_blend_shows_between_and_restores) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.vehicle_count = 2;
    funk::sim::RaceSim race;
    std::string error;
    check(race.load(options, error), "load: " + error);
    for (int i = 0; i < 400; i++) race.step();

    funk::sim::Blend blend;
    std::vector<funk::Point> scroll{{100, 200}, {40, 60}};
    blend.remember(race, scroll);
    const auto before = race.vehicles[0].position;
    race.step();
    scroll[0].x += 10;
    scroll[1].y += 20;
    const auto after = race.vehicles[0].position;
    std::ostringstream state, restored;
    funk::sim::write_record(state, race, true);

    blend.apply(race, 0.5f, scroll);
    const auto& shown = race.vehicles[0].position;
    check(before.x != after.x || before.y != after.y, "the vehicle moves");
    check(
        std::abs(shown.x - (before.x + after.x) / 2) < 0.001f && std::abs(shown.y - (before.y + after.y) / 2) < 0.001f,
        "half way between the two steps");
    check(scroll[0].x == 105 && scroll[0].y == 200 && scroll[1].x == 40 && scroll[1].y == 70, "both views too");

    blend.restore(race, scroll);
    funk::sim::write_record(restored, race, true);
    check(state.str() == restored.str(), "the race is as it was");
    check(scroll[0].x == 110 && scroll[0].y == 200 && scroll[1].x == 40 && scroll[1].y == 80, "and the views");

    // a quarter step after the last one; original mode draws the current step
    const auto quarter = funk::sim::Blend::kStep / 4.0f;
    int at = 0;
    blend.draw_between(race, scroll, quarter, false, [&] { at = scroll[0].x; });
    check(at == 103 && scroll[0].x == 110, "a picture between the steps, restored");
    blend.draw_between(race, scroll, quarter, true, [&] { at = scroll[0].x; });
    check(at == 110, "original mode shows the step");
}
