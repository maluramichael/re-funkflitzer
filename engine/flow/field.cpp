#include "flow/field.h"

#include "flow/opponents.h"
#include "flow/sort_entries.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <utility>

namespace funk {

namespace {

constexpr int kMaxCars = 4;  // ViewList::Add (0x004165a0) takes no more

bool in_field(const std::vector<RacerEntry>& entries, const std::string& name) {
    return std::any_of(entries.begin(), entries.end(), [&](const RacerEntry& e) { return e.name == name; });
}

RacerEntry computer_entry(const Opponent& opponent) {
    RacerEntry e;
    e.name = opponent.name;
    e.vehicle = opponent.car;
    e.paint = opponent.color;
    return e;
}

// CompareOpponents (0x00430260): all opponents, first those whose upgrades are closest to the ones player 1 races
// with, so at least the minimum of RaceComputer.
std::vector<Opponent> closest_opponents(Session& session) {
    static const char* const kMinimumKeys[3] = {"MinTires", "MinShocks", "MinMotor"};  // g_upgradeKeys, 0x46b518
    const PlayerFile& player = session.profile(1);
    std::array<int, 3> mine{};
    for (std::size_t k = 0; k < mine.size(); ++k) {
        const int minimum = std::clamp(session.game_ini.get_int("RaceComputer", kMinimumKeys[k], 2), 0, 4);
        mine[k] = std::max(player.levels[static_cast<std::size_t>(player.car - 1)][k], minimum);
    }
    const CupRules rules = session.cup();
    const auto distance = [&](const Opponent& opponent) {
        int levels[3];
        rules.upgrades(opponent.name, player.difficulty, levels);
        int sum = 0;
        for (std::size_t k = 0; k < mine.size(); ++k) sum += std::abs(levels[k] - mine[k]);
        return sum;
    };
    std::vector<Opponent> opponents(kOpponents.begin(), kOpponents.end());
    sort_entries(opponents, [&](const Opponent& a, const Opponent& b) { return distance(a) - distance(b); });
    return opponents;
}

constexpr int kAnyCar = 4;

// Up to `count` opponents that are not in the field yet, of the car type `car` (Prefs::computer_vehicle).
void add_random_opponents(Session& session, std::vector<RacerEntry>& field, int count, int car) {
    for (int k = 0, added = 0; added < count && k < 1000; ++k) {
        const Opponent& o = kOpponents[session.random() % kOpponents.size()];
        // the type minus one
        if (car < kAnyCar && o.car != car + 1) continue;
        if (in_field(field, o.name)) continue;
        field.push_back(computer_entry(o));
        ++added;
    }
}

}  // namespace

// 0x00430030
void build_field(Session& session) {
    std::vector<RacerEntry> field;
    int difficulty = 1;  // 0 as soon as one human plays easy; the computer cars play the same
    for (int seat = 1; seat <= session.human_count; ++seat) {
        const PlayerFile& profile = session.profile(seat);
        RacerEntry e;
        e.name = profile.name;
        e.human = true;
        e.vehicle = profile.car;
        e.paint = profile.colors[static_cast<std::size_t>(profile.car - 1)];
        e.tires = profile.levels[static_cast<std::size_t>(profile.car - 1)][0];
        e.shocks = profile.levels[static_cast<std::size_t>(profile.car - 1)][1];
        e.motor = profile.levels[static_cast<std::size_t>(profile.car - 1)][2];
        field.push_back(e);
        if (!profile.difficulty) difficulty = 0;
    }

    const Prefs& prefs = session.prefs;
    if (session.human_count == 1 || prefs.computer_opponents_m) {
        const int free_places = kMaxCars - static_cast<int>(field.size());
        const int count = std::min(std::clamp(prefs.computer_opponents, 0, 3), free_places);
        if (session.mode == 0 && difficulty == 0 && prefs.computer_vehicle == 4) {
            const std::vector<Opponent> closest = closest_opponents(session);
            for (int k = 0; k < count; ++k) field.push_back(computer_entry(closest[static_cast<std::size_t>(k)]));
        } else {
            add_random_opponents(session, field, count, prefs.computer_vehicle);
        }
    }
    session.race.easy = difficulty == 0;
    session.race.laps = prefs.race_length;
    apply_prefs(session.race, prefs);

    // the order on the grid: the first car takes a random place, the others follow
    const std::size_t n = field.size();
    const std::size_t place = n ? session.random() % n : 0;
    for (std::size_t v = 0; v < n; ++v) field[v].grid = static_cast<int>((place + v) % n);
    session.race.entries = std::move(field);
}

RaceSetup demo_field(Session& session) {
    constexpr int kSuperCup = 2;
    RaceSetup race;
    race.demo = true;
    const std::vector<CupTrack> tracks = cup_tracks(kSuperCup, session.game_ini, session.tracks, session.random);
    if (!tracks.empty()) {
        const CupTrack& track = tracks[session.random() % tracks.size()];
        race.track = track.name;
        race.track_title = track.title;
    }
    add_random_opponents(session, race.entries, kMaxCars, kAnyCar);
    race.easy = false;
    race.laps = session.prefs.race_length;
    apply_prefs(race, session.prefs);
    return race;
}

void apply_prefs(RaceSetup& race, const Prefs& prefs) {
    race.power_ups = prefs.power_ups != 0;
    race.show_names = prefs.show_names != 0;
    race.show_map = prefs.show_map != 0;
    race.ambient = prefs.ambient != 0;
    race.gamma = prefs.gamma;
    race.flip_view = prefs.flip_view != 0;
    race.game_pad = prefs.game_pad != 0;
    race.fixed_laps = prefs.race_type == 0;
}

}  // namespace funk
