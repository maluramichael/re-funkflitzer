// The cheat words of the original (flow/cheats.h) and what they do in a race.
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string>
#include <vector>

#include "flow/cheats.h"
#include "re/test.h"
#include "re/vk.h"
#include "sim/race_sim.h"
#include "sim/vecmath.h"

using re::test::check;

namespace {

constexpr int kSoundOn = 0xbc6;
constexpr int kSoundOff = 0xbc7;

// What the last character of `text` completes.
funk::Cheats::Toggle type(funk::Cheats& cheats, const std::string& text) {
    funk::Cheats::Toggle last;
    for (const char c : text) last = cheats.key(0, c);
    return last;
}

struct Word {
    const char* text;
    bool funk::Cheats::* on;
};

const std::vector<Word> kWords{
    {"MONEY", &funk::Cheats::money},   {"WIN", &funk::Cheats::win},           {"BOUNCY", &funk::Cheats::bouncy},
    {"STICKY", &funk::Cheats::sticky}, {"SLIPPERY", &funk::Cheats::slippery}, {"TURBO", &funk::Cheats::turbo},
    {"WAR", &funk::Cheats::war},       {"GHOST", &funk::Cheats::ghost},       {"HITME", &funk::Cheats::hitme},
    {"MOON", &funk::Cheats::moon},     {"HEAVY", &funk::Cheats::heavy}};

// One computer car and the player on frogpond for one lap, the step where the race runs.
void load_race(funk::sim::RaceSim& sim, const std::string& game_dir, const std::string& name) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.vehicle_count = 2;
    options.human = true;
    options.human_name = name;
    options.laps = 1;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    sim.sound.enabled = true;
    for (int i = 0; i < 1000 && !sim.running; ++i) sim.step();
    check(sim.running, "the race starts");
}

// The cheats that change driving. No recording of the original has one switched on, so these check the direction of
// each and, where it can be said, the exact value of the code (docs/original.md).

// A race of computer cars on frogpond at the moment it starts, without boxes on the track.
void start_race(funk::sim::RaceSim& sim, const std::string& game_dir, int cars,
                std::initializer_list<bool funk::Cheats::*> on) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.vehicle_count = cars;
    options.laps = 3;
    options.power_ups = 0;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    for (int i = 0; i < 1000 && !sim.running; ++i) sim.step();
    check(sim.running, "the race starts");
    for (bool funk::Cheats::* cheat : on) sim.cheats.*cheat = true;
}

constexpr int kSteps = 600;

float progress_after_the_race(const std::string& game_dir, std::initializer_list<bool funk::Cheats::*> on) {
    funk::sim::RaceSim sim;
    start_race(sim, game_dir, 1, on);
    for (int i = 0; i < kSteps; ++i) sim.step();
    return sim.vehicles[0].progress;
}

// How far the car slides to its side in the race, over all steps.
double slide(const std::string& game_dir, std::initializer_list<bool funk::Cheats::*> on) {
    funk::sim::RaceSim sim;
    start_race(sim, game_dir, 1, on);
    double sum = 0;
    for (int i = 0; i < kSteps; ++i) {
        sim.step();
        const funk::sim::Vehicle& car = sim.vehicles[0];
        if ((car.unk0xc4 & 4) != 4)
            sum += std::fabs(funk::sim::dot(car.velocity, funk::sim::get_column(car.matrix, 1)));
    }
    return sum;
}

struct Fall {
    int steps = 0;   // in the air
    funk::Vec3 end;  // where the car is after the race
};

// The race begins with a fall from 20 units.
Fall fall(const std::string& game_dir, std::initializer_list<bool funk::Cheats::*> on) {
    funk::sim::RaceSim sim;
    start_race(sim, game_dir, 1, on);
    funk::sim::Vehicle& car = sim.vehicles[0];
    car.position.z += 20.0f;
    Fall result;
    bool down = false;
    for (int i = 0; i < kSteps; ++i) {
        sim.step();
        down = down || (i > 0 && car.wheel_contact != 0);
        if (!down) ++result.steps;
    }
    result.end = car.position;
    return result;
}

}  // namespace

RE_TEST(cheats_every_word_switches_on_and_off) {
    for (const Word& word : kWords) {
        funk::Cheats cheats;
        const funk::Cheats::Toggle on = type(cheats, word.text);
        check(on.message == std::string(word.text) + " aktiviert", on.message);
        check(on.sound == kSoundOn && cheats.*word.on, std::string(word.text) + " is on");
        const funk::Cheats::Toggle off = type(cheats, word.text);
        check(off.message == std::string(word.text) + " deaktiviert", off.message);
        check(off.sound == kSoundOff && !(cheats.*word.on), std::string(word.text) + " is off");
    }
}

RE_TEST(cheats_take_small_letters) {
    funk::Cheats cheats;
    check(type(cheats, "Win").message == "WIN aktiviert", "mixed case");
}

// A letter that does not fit starts the word over and is not taken as its first letter.
RE_TEST(cheats_a_wrong_letter_starts_the_word_over) {
    funk::Cheats cheats;
    check(type(cheats, "MMONEY").message.empty() && !cheats.money, "the second M is lost with the first");
    check(type(cheats, "MONXEY").message.empty(), "a wrong letter in the middle");
    check(type(cheats, "MONEY").message == "MONEY aktiviert", "and from the start it works");
}

RE_TEST(cheats_a_key_without_character_starts_the_word_over) {
    funk::Cheats cheats;
    for (const int vk : {re::kVkLeft, re::kVkShift, re::kVkEscape, re::kVkF1}) {
        type(cheats, "WI");
        cheats.key(vk, 0);
        check(type(cheats, "N").message.empty(), "after the key " + std::to_string(vk));
    }
    // the key of a letter comes before its character and changes nothing
    type(cheats, "WI");
    cheats.key('N', 0);
    check(type(cheats, "N").message == "WIN aktiviert", "a letter key");
}

RE_TEST(cheats_only_for_the_player_i_cheat) {
    check(funk::may_cheat("i cheat") && funk::may_cheat("I Cheat"), "the name in any case");
    check(!funk::may_cheat("i cheat2") && !funk::may_cheat("i chea") && !funk::may_cheat(""), "no other name");
}

RE_TEST_DATA(cheats_win_ends_the_race_for_i_cheat) {
    funk::sim::RaceSim sim;
    load_race(sim, game_dir, "I Cheat");
    for (const char c : std::string("win")) sim.type_cheat(0, c);
    check(sim.message == "WIN aktiviert" && sim.message_end == sim.frames + 180, sim.message);
    const auto commands = sim.sound.take();
    check(!commands.empty() && commands.back().sound == kSoundOn, "the sound of a cheat");
    sim.step();
    const funk::sim::Vehicle& player = sim.vehicles[0];
    check(player.is_finished() && player.rank == 1, "the player is first and done");
    check(!sim.cheats.win, "WIN is used up");
    sim.step();
    check(sim.is_over(), "the race is over");
    std::string error;
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    check(sim.load(options, error), "load: " + error);
    check(sim.message.empty(), "a new race starts without the message");
}

RE_TEST_DATA(cheats_win_does_nothing_for_another_name) {
    funk::sim::RaceSim sim;
    load_race(sim, game_dir, "Homer");
    for (const char c : std::string("WIN")) sim.type_cheat(0, c);
    sim.step();
    check(!sim.vehicles[0].is_finished() && !sim.is_over(), "the race goes on");
    check(sim.cheats.win, "WIN stays on");
}

RE_TEST_DATA(cheats_turbo_is_faster) {
    const float without = progress_after_the_race(game_dir, {});
    const float with = progress_after_the_race(game_dir, {&funk::Cheats::turbo});
    check(with > without, "progress " + std::to_string(without) + ", with TURBO " + std::to_string(with));
}

RE_TEST_DATA(cheats_turbo_doubles_the_top_speed) {
    funk::sim::RaceSim sim;
    start_race(sim, game_dir, 1, {});
    const float once = sim.vehicles[0].rubber_band(0.7f);
    sim.cheats.turbo = true;
    check(once == 0.7f && sim.vehicles[0].rubber_band(0.7f) == 1.4f, "0.7 and 1.4");
}

RE_TEST_DATA(cheats_sticky_and_slippery_change_the_slide) {
    const double without = slide(game_dir, {});
    const double sticky = slide(game_dir, {&funk::Cheats::sticky});
    const double slippery = slide(game_dir, {&funk::Cheats::slippery});
    check(sticky < without && without < slippery, "slide " + std::to_string(without) + ", STICKY " +
                                                      std::to_string(sticky) + ", SLIPPERY " +
                                                      std::to_string(slippery));
    check(slide(game_dir, {&funk::Cheats::sticky, &funk::Cheats::slippery}) == sticky, "STICKY goes first");
}

RE_TEST_DATA(cheats_moon_and_heavy_change_a_fall) {
    const Fall without = fall(game_dir, {});
    const Fall moon = fall(game_dir, {&funk::Cheats::moon});
    const Fall heavy = fall(game_dir, {&funk::Cheats::heavy});
    check(heavy.steps < without.steps && without.steps < moon.steps,
          "steps in the air " + std::to_string(without.steps) + ", MOON " + std::to_string(moon.steps) + ", HEAVY " +
              std::to_string(heavy.steps));
    const Fall both = fall(game_dir, {&funk::Cheats::moon, &funk::Cheats::heavy});
    check(both.steps == without.steps && both.end.x == without.end.x && both.end.y == without.end.y &&
              both.end.z == without.end.z,
          "half of double is the race without them, to the bit");
}

// A wall gives back the whole speed instead of a part of it, and so do two cars of the same weight.
RE_TEST_DATA(cheats_bouncy_gives_the_whole_speed_back) {
    for (const bool bouncy : {false, true}) {
        funk::sim::RaceSim sim;
        start_race(sim, game_dir, 2, {});
        sim.cheats.bouncy = bouncy;
        funk::sim::Vehicle& car = sim.vehicles[0];
        funk::sim::Vehicle& other = sim.vehicles[1];
        car.velocity = {-0.5f, 0.25f, 0.0f};
        car.bounce_off_wall({1.0f, 0.0f});
        check(bouncy ? car.velocity.x == 0.5f : car.velocity.x < 0.5f, "wall " + std::to_string(car.velocity.x));
        check(car.velocity.y == 0.25f, "along the wall nothing changes");

        car.velocity = {0.5f, 0.0f, 0.0f};
        other.velocity = {};
        other.position = {car.position.x + 1.0f, car.position.y, car.position.z};
        car.bounce_off_vehicle(car.position, other);
        check(bouncy ? other.velocity.x == 0.5f : other.velocity.x < 0.5f, "car " + std::to_string(other.velocity.x));
    }
}

RE_TEST_DATA(cheats_war_always_has_a_rocket) {
    for (const bool war : {false, true}) {
        funk::sim::RaceSim sim;
        start_race(sim, game_dir, 2, {});
        sim.cheats.war = war;
        funk::sim::Vehicle& car = sim.vehicles[0];
        int armed = 0;
        int fired = 0;
        for (int i = 0; i < kSteps; ++i) {
            sim.step();
            const bool flies = sim.weapons.is_using(car.index);
            if (flies || car.pickup.type == 2) ++armed;
            if (flies || !car.pickup.type) continue;
            car.pickup.use(sim, car, true);
            ++fired;
        }
        check(war ? armed == kSteps && fired > 1 : armed == 0,
              "armed for " + std::to_string(armed) + " steps, " + std::to_string(fired) + " rockets");
    }
}

RE_TEST_DATA(cheats_ghost_is_immune_until_it_ends) {
    funk::sim::RaceSim sim;
    start_race(sim, game_dir, 2, {});
    funk::sim::Vehicle& car = sim.vehicles[0];
    sim.step();
    check(!car.is_immune(), "not immune without it");
    sim.cheats.ghost = true;
    int immune = 0;
    for (int i = 0; i < kSteps; ++i) {
        sim.step();
        if (car.is_immune() && sim.vehicles[1].is_immune()) ++immune;
    }
    check(immune == kSteps, "both cars for " + std::to_string(immune) + " steps");
    sim.vehicles[1].position = car.position;
    check(car.find_overlap(car.position) == nullptr, "cars drive through each other");
    sim.cheats.ghost = false;
    sim.step();
    check(!car.is_immune(), "and it ends");
}

// A human car stands 20 units ahead of an easy computer on its way: it goes around, with HITME it drives into it.
RE_TEST_DATA(cheats_hitme_makes_the_computer_ram_a_human) {
    for (const bool hitme : {false, true}) {
        funk::sim::SimOptions options;
        options.game_dir = game_dir;
        options.laps = 3;
        options.power_ups = 0;
        options.drivers.resize(2);
        options.drivers[0] = {"Player", true};
        options.drivers[1] = {"Homer", false};
        for (funk::sim::SimDriver& driver : options.drivers) driver.normal = hitme;  // with HITME a normal race too
        funk::sim::RaceSim sim;
        std::string error;
        check(sim.load(options, error), "load: " + error);
        while (!sim.running) sim.step();
        sim.cheats.hitme = hitme;
        funk::sim::Vehicle& human = sim.vehicles[0];
        const funk::sim::Vehicle& computer = sim.vehicles[1];
        human.position.z += 100.0f;  // out of the way until the computer has its aim
        sim.step();
        const float x = computer.aim.x - computer.position.x;
        const float y = computer.aim.y - computer.position.y;
        const float part = 20.0f / std::hypot(x, y);
        human.position = {computer.position.x + x * part, computer.position.y + y * part, computer.position.z};
        human.velocity = {};
        const funk::Vec3 stands = human.position;
        sim.step();
        const float beside = std::hypot(computer.aim.x - stands.x, computer.aim.y - stands.y);
        check(hitme ? beside < 0.1f : beside > 3.0f, "aims " + std::to_string(beside) + " beside the human");
        float pushed = 0;
        for (int i = 0; i < kSteps; ++i) {
            sim.step();
            pushed = std::max(pushed, std::hypot(human.position.x - stands.x, human.position.y - stands.y));
        }
        // going around it, the cars may still touch
        check(hitme ? pushed > 10.0f : pushed < 5.0f, "the human is pushed by " + std::to_string(pushed));
    }
}
