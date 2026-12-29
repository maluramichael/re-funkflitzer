// The field of a race: the order of the cars (index of the vehicle, so its colour) and their places on the grid are two
// different things (ShowTrackSelection 0x00430030, Players::SetupViews 0x00427d30).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "data/playerfile.h"
#include "flow/field.h"
#include "flow/session.h"
#include "re/test.h"
#include "sim/race_runner.h"
#include "sim/race_sim.h"

using re::test::check;

namespace {

// Every place from 0 on is taken once.
bool full_grid(const funk::RaceSetup& race) {
    std::vector<int> places;
    places.reserve(race.entries.size());
    for (const funk::RacerEntry& entry : race.entries) places.push_back(entry.grid);
    std::sort(places.begin(), places.end());
    for (std::size_t i = 0; i < places.size(); ++i) {
        if (places[i] != static_cast<int>(i)) return false;
    }
    return !places.empty();
}

// A race of one player against three computer cars. Upgrades without an entry in the .ini are 4.
void set_up_single_race(funk::Session& session, int difficulty) {
    const std::string text =
        "[RaceComputer]\nMinTires=1\nMinShocks=1\nMinMotor=1\n"
        "[Ace]\nEasyTires=0\nEasyShocks=0\nEasyMotor=0\n"
        "[Tony]\nEasyTires=1\nEasyShocks=1\nEasyMotor=2\n"
        "[Jaz]\nEasyTires=3\nEasyShocks=1\nEasyMotor=1\n"
        "[Endo]\nEasyTires=1\nEasyShocks=3\nEasyMotor=1\n"
        "[Louie]\nEasyTires=1\nEasyShocks=1\nEasyMotor=3\n";
    const std::vector<std::uint8_t> bytes(text.begin(), text.end());
    std::string error;
    check(session.game_ini.parse({bytes.data(), bytes.size()}, error), "the .ini: " + error);
    session.profiles = {funk::new_player("One")};
    session.profiles[0].difficulty = difficulty;
    for (auto& levels : session.profiles[0].levels) levels = {0, 0, 0};
}

// The names of the computer cars, one list per seed.
std::set<std::vector<std::string>> opponents_by_seed(funk::Session& session) {
    std::set<std::vector<std::string>> lists;
    for (unsigned seed = 1; seed <= 40; ++seed) {
        session.random.seed(seed);
        funk::build_field(session);
        std::vector<std::string> names;
        for (const funk::RacerEntry& entry : session.race.entries) {
            if (!entry.human) names.push_back(entry.name);
        }
        check(names.size() == 3, "three computer cars");
        lists.insert(names);
    }
    return lists;
}

}  // namespace

RE_TEST(field_keeps_the_order_of_the_players) {
    funk::Session session("", "");
    session.profiles = {funk::new_player("One"), funk::new_player("Two")};
    session.prefs.computer_opponents_m = 1;
    session.prefs.computer_opponents = 2;
    for (const int humans : {1, 2}) {
        session.human_count = humans;
        std::set<int> places;
        for (unsigned seed = 1; seed <= 40; ++seed) {
            session.random.seed(seed);
            funk::build_field(session);
            const auto& entries = session.race.entries;
            check(entries.size() == static_cast<std::size_t>(humans) + 2, "the field is full");
            for (std::size_t i = 0; i < entries.size(); ++i)
                check(entries[i].human == (i < static_cast<std::size_t>(humans)), "humans first, then the computer");
            check(entries[0].name == "One" && (humans == 1 || entries[1].name == "Two"), "player 1 has index 0");
            check(full_grid(session.race), "every place on the grid once");
            places.insert(entries[0].grid);
        }
        check(places.size() == static_cast<std::size_t>(humans) + 2, "player 1 starts from every place");
    }
}

// CompareOpponents: the player without upgrades races with the minimum 1, 1, 1. So Tony (distance 1) comes before Jaz
// and Endo (2), Louie (2 as well) stands behind them in the table, and Ace (3) would be the closest without the
// minimum.
RE_TEST(field_of_an_easy_race_has_the_closest_opponents) {
    funk::Session session("", "");
    set_up_single_race(session, 0);
    const std::set<std::vector<std::string>> expected = {{"Tony", "Jaz", "Endo"}};
    check(opponents_by_seed(session) == expected, "the closest three, equal ones in the order of the table");

    for (auto& levels : session.profiles[0].levels) levels = {3, 1, 1};
    const auto upgraded = opponents_by_seed(session);
    check(upgraded.size() == 1 && upgraded.begin()->front() == "Jaz", "the upgrades of the player decide");
}

RE_TEST(field_stays_random_when_hard_or_with_a_chosen_car) {
    funk::Session session("", "");
    set_up_single_race(session, 1);
    check(opponents_by_seed(session).size() > 1, "hard draws at random");

    set_up_single_race(session, 0);
    session.prefs.computer_vehicle = 2;
    check(opponents_by_seed(session).size() > 1, "a chosen car type draws at random");
    for (const funk::RacerEntry& entry : session.race.entries)
        check(entry.human || entry.vehicle == 3, "only the chosen car type");
}

RE_TEST(field_of_two_players_has_four_cars_at_most) {
    funk::Session session("", "");
    session.mode = 2;
    session.human_count = 2;
    session.profiles = {funk::new_player("One"), funk::new_player("Two")};
    session.prefs.computer_opponents_m = 1;
    session.prefs.computer_opponents = 3;
    funk::build_field(session);
    check(session.race.entries.size() == 4, "two players and two computer cars");
    check(full_grid(session.race), "every place on the grid once");
}

RE_TEST(field_of_a_cup_has_the_player_first) {
    funk::Session session("", "");
    funk::PlayerFile profile = funk::new_player("One");
    profile.difficulty = 1;  // easy sorts the qualifying by the upgrades, which puts the player on the first place
    std::set<int> places;
    for (unsigned seed = 1; seed <= 40; ++seed) {
        session.random.seed(seed);
        funk::CupTrack track;
        track.name = "FROGPOND";
        check(session.cup().begin(profile, 0, {track}), "the cup begins");
        const funk::RaceSetup race = session.cup().race(profile, session.tracks, 5);
        check(race.entries.size() == 4 && race.entries[0].human && race.entries[0].name == "One", "index 0");
        check(full_grid(race), "every place on the grid once");
        if (!race.entries.empty()) places.insert(race.entries[0].grid);
    }
    check(places.size() == 4, "the player starts from every place");
}

// The simulation puts a car on its place of the grid and keeps its index, and the result names the entries by it.
RE_TEST_DATA(field_starts_on_the_places_of_the_grid) {
    funk::RaceSetup setup;
    setup.track = "FROGPOND";
    for (const int grid : {2, 3, 0, 1}) {
        funk::RacerEntry entry;
        entry.name = "Car" + std::to_string(grid);
        entry.human = setup.entries.empty();
        entry.grid = grid;
        setup.entries.push_back(entry);
    }
    funk::sim::RaceSim race;
    std::string error;
    check(race.load(funk::sim::options_for(setup, game_dir, 1, true), error), "load: " + error);
    if (!error.empty()) return;
    check(race.player() == 0, "player 1 is vehicle 0");
    for (const funk::sim::Vehicle& car : race.vehicles) {
        const int grid = setup.entries[static_cast<std::size_t>(car.index)].grid;
        const auto& start = race.route.starts[static_cast<std::size_t>(grid)];
        check(
            car.view_number == grid && std::abs(car.position.x - start.x) < 1 && std::abs(car.position.y - start.y) < 1,
            car.view_name + " stands on place " + std::to_string(grid));
    }
    for (const funk::RacerResult& r : funk::sim::result_of(race, false).order)
        check(race.vehicles[static_cast<std::size_t>(r.entry)].view_name ==
                  setup.entries[static_cast<std::size_t>(r.entry)].name,
              "the result names the entry");
}
