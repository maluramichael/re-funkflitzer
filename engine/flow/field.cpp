#include "flow/field.h"

#include <algorithm>
#include <utility>

namespace funk {

namespace {

struct Opponent {
    const char* name;
    int car;
    int color;
};

// g_opponents, 0x46a5f8
const Opponent kOpponents[15] = {{"Servo", 1, 1},   {"Ace", 1, 2},   {"Rayla", 1, 3},     {"Flash", 1, 4},
                                 {"Ski", 2, 1},     {"Tony", 2, 2},  {"Sarge", 2, 3},     {"Racer XXL", 3, 1},
                                 {"Cameron", 3, 2}, {"Turlo", 3, 3}, {"CyberFish", 3, 4}, {"Jaz", 4, 1},
                                 {"Herb", 4, 2},    {"Endo", 4, 3},  {"Louie", 4, 4}};

bool in_field(const std::vector<RacerEntry>& entries, const std::string& name) {
    return std::any_of(entries.begin(), entries.end(), [&](const RacerEntry& e) { return e.name == name; });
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
        const int count = std::clamp(prefs.computer_opponents, 0, 3);
        for (int k = 0, added = 0; added < count && k < 1000; ++k) {
            const Opponent& o = kOpponents[session.random() % 15];
            // computer_vehicle 4 allows every car type, else only the one chosen (the type minus one)
            if (prefs.computer_vehicle < 4 && o.car != prefs.computer_vehicle + 1) continue;
            if (in_field(field, o.name)) continue;
            RacerEntry e;
            e.name = o.name;
            e.vehicle = o.car;
            e.paint = o.color;
            field.push_back(e);
            ++added;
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

void apply_prefs(RaceSetup& race, const Prefs& prefs) {
    race.power_ups = prefs.power_ups != 0;
    race.show_names = prefs.show_names != 0;
    race.show_map = prefs.show_map != 0;
    race.flip_view = prefs.flip_view != 0;
    race.fixed_laps = prefs.race_type == 0;
}

}  // namespace funk
