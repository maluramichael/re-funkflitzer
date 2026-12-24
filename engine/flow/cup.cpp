#include "re/ci_path.h"
#include "flow/cup.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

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

// by cup kind: the places 1 to 16 of a heat, then 1 to 3 of the cup (g_prizes, 0x463278)
constexpr int kPrizes[4][19] = {
    {1250, 1100, 1000, 900, 1000, 850, 750, 700, 750, 600, 500, 400, 500, 350, 250, 150, 1500, 1200, 1000},
    {1250, 1100, 1000, 900, 1000, 850, 750, 700, 750, 600, 500, 400, 500, 350, 250, 150, 2500, 1500, 1000},
    {1250, 1100, 1000, 900, 1000, 850, 750, 700, 750, 600, 500, 400, 500, 350, 250, 150, 4500, 2500, 1500},
    {1250, 1100, 1000, 900, 1000, 850, 750, 700, 750, 600, 500, 400, 500, 350, 250, 150, 2500, 1500, 1000}};

constexpr int kPlacePoints[16] = {20, 17, 15, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};  // g_placePoints, 0x4633a8
const char* const kHeatNames[4] = {"A-HAUPT", "B-HAUPT", "C-HAUPT", "D-HAUPT"};            // g_heatNames, 0x468dec
const char* const kKindNames[4] = {"Amateurstrecken", "Profistrecken", "Super-Strecke", "Zufallsstrecke"};
const char* const kKindTexts[4] = {
    "Einfache Strecken mit kleinen Spr\xfcngen und wenigen Fallen.  Eine optimale Spielwiese f\xfcr Anf\xe4nger.",
    "Komplexe Kurse mit weiten Spr\xfcngen und spektakul\xe4ren Kurven.  Fortgeschrittene Fahrer haben hier ihren "
    "Spa\xdf!",
    "Eine Kombination aus Amateur- und Profistrecken mit insgesamt acht Rennen.  Schnelle Qualifizierungsrunden sind "
    "hier der Schl\xfcssel zum Erfolg.",
    "Rasen Sie \xfc"
    "ber vier zuf\xe4llig ausgew\xe4hlte Strecken und werden Sie zum Champion.",
};

// the cups of a game without an .ini (g_amateurTrackNames, g_proTrackNames, g_trackNames)
const std::vector<std::string> kDefaultLists[3] = {
    {"FROGPOND", "UNDERCON", "HILLBILLY", "BACKYARD"},
    {"EXTREME", "MINIGOLF", "HAUNTED", "ULTIMATE"},
    {"FROGPOND", "UNDERCON", "HILLBILLY", "BACKYARD", "EXTREME", "MINIGOLF", "HAUNTED", "ULTIMATE"}};

// TrackList::Load (0x4310c0): Track1 to Track10 of the section, or the defaults (InitProfiles, 0x4313b0)
std::vector<std::string> track_names(int list, const IniFile& ini) {
    static const char* const kSections[3] = {"Circuit1", "Circuit2", "SuperCircuit"};
    std::vector<std::string> names;
    for (int i = 0; i < 10; ++i) {
        const std::string name = ini.get_string(kSections[list], "Track" + std::to_string(i + 1), "");
        if (!name.empty()) names.push_back(name.substr(0, 19));
    }
    return names.empty() ? kDefaultLists[list] : names;
}

bool same_name(const std::string& a, const std::string& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char l, char r) {
               return std::tolower(static_cast<unsigned char>(l)) == std::tolower(static_cast<unsigned char>(r));
           });
}

}  // namespace

IniFile read_game_ini(const std::string& game_dir) {
    std::ifstream in(re::ci_path(game_dir + "/RCRacers.ini"), std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    IniFile ini;
    std::string error;
    if (!bytes.empty()) ini.parse({bytes.data(), bytes.size()}, error);
    return ini;
}

const char* cup_kind_name(int mode) {
    return kKindNames[mode & 3];
}

const char* cup_kind_text(int mode) {
    return kKindTexts[mode & 3];
}

std::vector<CupTrack> cup_tracks(int mode, const IniFile& game_ini, const TrackList& tracks, std::mt19937& random) {
    std::vector<std::string> names;
    if (mode == 3) {  // TrackList::Shuffle: four different ones of the super cup, if it has four
        const std::vector<std::string> super = track_names(2, game_ini);
        if (super.size() >= 4) {
            while (names.size() < 4) {
                const std::string& pick = super[random() % super.size()];
                if (std::none_of(names.begin(), names.end(), [&](const std::string& n) { return same_name(n, pick); }))
                    names.push_back(pick);
            }
        }
    } else {
        names = track_names(std::clamp(mode, 0, 2), game_ini);
    }
    std::vector<CupTrack> out;
    for (const std::string& name : names) {
        const TrackInfo* info = tracks.find(name);
        if (info == nullptr || info->title.empty()) continue;  // TrackList::Has
        out.push_back(
            {info->name.substr(0, 11), info->title.substr(0, 31), info->description.substr(0, 199), info->difficulty});
    }
    return out;
}

int compare_points(const CupPlayer& a, const CupPlayer& b) {
    return b.points - a.points;
}

int compare_times(const CupPlayer& a, const CupPlayer& b) {
    return a.laps == b.laps ? a.time - b.time : b.laps - a.laps;
}

int compare_heats(const CupPlayer& a, const CupPlayer& b) {
    return a.heat == b.heat ? compare_times(a, b) : a.heat - b.heat;
}

std::vector<int> sort_cup(const Cup& cup, int (*compare)(const CupPlayer&, const CupPlayer&)) {
    std::vector<int> order(cup.players.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = static_cast<int>(i);
    for (int i = static_cast<int>(order.size()) - 1; i >= 0; i--) {
        for (int j = 1; j <= i; j++) {
            const auto a = static_cast<std::size_t>(order[static_cast<std::size_t>(j - 1)]);
            const auto b = static_cast<std::size_t>(order[static_cast<std::size_t>(j)]);
            if (compare(cup.players[a], cup.players[b]) > 0)
                std::swap(order[static_cast<std::size_t>(j - 1)], order[static_cast<std::size_t>(j)]);
        }
    }
    return order;
}

void CupRules::upgrades(const std::string& name, int difficulty, int levels[3]) const {
    const std::string prefix = difficulty ? "" : "Easy";
    levels[0] = ini_.get_int(name, prefix + "Tires", 4);
    levels[1] = ini_.get_int(name, prefix + "Shocks", 4);
    levels[2] = ini_.get_int(name, prefix + "Motor", 4);
}

bool CupRules::begin(PlayerFile& profile, int mode, std::vector<CupTrack> tracks) {
    clear_cup(profile);
    if (tracks.empty()) return false;
    Cup& cup = profile.cup;
    cup.active = true;
    cup.mode = mode;
    if (tracks.size() > 18) tracks.resize(18);
    cup.tracks = std::move(tracks);
    CupPlayer self;
    self.name = profile.name;
    self.car = profile.car;
    self.color = profile.colors[static_cast<std::size_t>(profile.car - 1)];
    self.credits = profile.credits;
    cup.players.push_back(self);
    for (const Opponent& o : kOpponents) {
        CupPlayer entry;
        entry.name = o.name;
        entry.car = o.car;
        entry.color = o.color;
        cup.players.push_back(entry);
    }
    start_track(profile, 0);
    return true;
}

void CupRules::start_track(PlayerFile& profile, int track) {
    Cup& cup = profile.cup;
    const int count = static_cast<int>(cup.players.size());
    std::vector<int> order(cup.players.size());
    cup.current = track;
    cup.in_heats = 0;

    // pick: the next of the players without a group, chosen at random
    auto pick_rest = [&](int from) {
        for (int next = from; next < count; next++) {
            const int range = count - next;
            const int pick = static_cast<int>(random_() % static_cast<unsigned>(range));
            int found = 0;
            for (int j = 0; j < count; j++) {
                CupPlayer& p = cup.players[static_cast<std::size_t>(j)];
                if (p.heat) continue;
                if (found == pick) {
                    p.heat = 1;
                    order[static_cast<std::size_t>(next)] = j;
                    break;
                }
                found++;
            }
        }
    };

    if (!profile.difficulty) {
        // the first group gets those whose cars are upgraded most like the one of the player
        const auto& mine = profile.levels[static_cast<std::size_t>(profile.car - 1)];
        for (int i = 0; i < count; i++) {
            CupPlayer& entry = cup.players[static_cast<std::size_t>(i)];
            entry.heat = 0;
            entry.time = 0;
            entry.laps = 0;
            if (i > 0) {
                int levels[3];
                upgrades(entry.name, profile.difficulty, levels);
                for (int k = 0; k < 3; k++) entry.time += std::abs(levels[k] - mine[static_cast<std::size_t>(k)]);
            }
        }
        order = sort_cup(cup, compare_times);
        for (int first = 0; first < 4 && first < count; first++)
            cup.players[static_cast<std::size_t>(order[static_cast<std::size_t>(first)])].heat = 1;
        pick_rest(4);
    } else {
        for (CupPlayer& p : cup.players) p.heat = 0;
        pick_rest(0);
    }

    for (int place = 0; place < count; place++) {
        CupPlayer& p = cup.players[static_cast<std::size_t>(order[static_cast<std::size_t>(place)])];
        p.heat = place / 4;
        p.position = place % 4;
        p.time = 0;
        p.laps = 0;
    }
}

bool CupRules::next_track(PlayerFile& profile) {
    const int next = profile.cup.current + 1;
    if (next >= static_cast<int>(profile.cup.tracks.size())) return false;
    start_track(profile, next);
    return true;
}

void CupRules::draw_heats(Cup& cup) {
    cup.in_heats = 1;
    const std::vector<int> order = sort_cup(cup, compare_times);
    for (std::size_t place = 0; place < order.size(); place++) {
        CupPlayer& p = cup.players[static_cast<std::size_t>(order[place])];
        p.heat = static_cast<int>(place) / 4;
        p.position = static_cast<int>(place) % 4;
    }
}

int CupRules::prize(const Cup& cup, int place) {
    if (place < -3 || place >= 16) return 0;
    if (place < 0) place = 15 - place;
    return kPrizes[cup.mode & 3][place];
}

int CupRules::laps(const Cup& cup, int race_length) {
    if (cup.in_heats) return race_length;
    return std::max(1, race_length * 6 / 10);
}

const char* CupRules::stage_name(const Cup& cup) {
    if (cup.in_heats) return kHeatNames[cup.players.empty() ? 0 : cup.players[0].heat & 3];
    return "QUALIFIZIERUNG";
}

RaceSetup CupRules::race(const PlayerFile& profile, const TrackList& tracks, int race_length) const {
    const Cup& cup = profile.cup;
    RaceSetup setup;
    setup.kind = RaceKind::Cup;
    if (cup.players.empty() || cup.current < 0 || cup.current >= static_cast<int>(cup.tracks.size())) return setup;
    const CupTrack& track = cup.tracks[static_cast<std::size_t>(cup.current)];
    const TrackInfo* info = tracks.find(track.name);
    setup.track = info ? info->name : track.name;
    setup.track_title = track.title;
    setup.laps = laps(cup, race_length);
    setup.easy = profile.difficulty == 0;
    setup.cup = TrackList::cup_number(track.name);
    setup.cup_track = cup.current;
    // the group of the player, each car on the grid slot of its position
    std::vector<std::pair<int, RacerEntry>> group;
    for (std::size_t i = 0; i < cup.players.size(); ++i) {
        const CupPlayer& p = cup.players[i];
        if (p.heat != cup.players[0].heat) continue;
        RacerEntry e;
        e.name = p.name;
        e.human = i == 0;
        e.vehicle = std::clamp(p.car, 1, 4);
        e.paint = p.color;
        if (e.human) {
            const auto& levels = profile.levels[static_cast<std::size_t>(e.vehicle - 1)];
            e.tires = levels[0];
            e.shocks = levels[1];
            e.motor = levels[2];
        }
        group.emplace_back(p.position, e);
    }
    std::stable_sort(group.begin(), group.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (auto& [position, entry] : group) setup.entries.push_back(std::move(entry));
    return setup;
}

// the frames of one lap of a computer player, from the three times of the track
int CupRules::lap_time(int difficulty, float best, float middle, float worst) {
    const int first = static_cast<int>(random_() % 1001);
    int random = static_cast<int>(random_() % 1001) + first;
    float seconds;
    if (!difficulty) {
        if (random <= 1000) {
            seconds = (middle - best) * static_cast<float>(random) * 0.001f + best;
        } else {
            random -= 1000;
            seconds = (worst - middle) * static_cast<float>(random) * 0.001f + middle;
        }
    } else if (random <= 1500) {
        seconds = (middle - best) * static_cast<float>(random) * (1.0f / 1500.0f) + best;
    } else {
        random -= 1500;
        seconds = (worst - middle) * static_cast<float>(random) * 0.002f + middle;
    }
    return static_cast<int>(std::lrint(seconds * 60.0f));  // __ftol of the original rounds to the nearest
}

void CupRules::evaluate(PlayerFile& profile, const RaceSetup& setup, const RaceResult& result, bool fixed_laps) {
    Cup& cup = profile.cup;
    const int difficulty = profile.difficulty;
    const int own_heat = cup.players.empty() ? 0 : cup.players[0].heat;
    const std::string& track =
        cup.tracks.empty() ? setup.track : cup.tracks[static_cast<std::size_t>(cup.current)].name;

    for (CupPlayer& entry : cup.players) {
        entry.prize = 0;
        entry.gain = 0;
        entry.time = 0;
        entry.laps = 0;
        if (entry.heat == own_heat) {  // the own group has driven, its times are in the result
            for (const RacerResult& r : result.order) {
                if (setup.entries[static_cast<std::size_t>(r.entry)].name != entry.name) continue;
                entry.time = static_cast<int>(r.time);
                entry.laps = r.laps_done;
            }
            continue;
        }
        float best = 0;
        float middle = 0;
        float worst = 0;
        const std::string key = (difficulty ? "HARD" : "EASY") + entry.name;
        if (std::sscanf(ini_.get_string(track, key, "").c_str(), "%f,%f,%f", &best, &middle, &worst) != 3 &&
            std::sscanf(ini_.get_string(track, "Default", "").c_str(), "%f,%f,%f", &best, &middle, &worst) != 3) {
            best = 59.0f;
            middle = 69.0f;
            worst = 79.0f;
        }
        if (fixed_laps) {
            entry.laps = setup.laps;
            for (int lap = 0; lap < setup.laps; lap++) entry.time += lap_time(difficulty, best, middle, worst);
        } else {
            while (entry.time < setup.laps * 3600) {  // Race::m_time
                entry.time += lap_time(difficulty, best, middle, worst);
                entry.laps++;
            }
        }
    }

    if (cup.in_heats) {
        std::vector<int> order = sort_cup(cup, compare_heats);
        for (std::size_t place = 0; place < order.size(); place++) {
            CupPlayer& p = cup.players[static_cast<std::size_t>(order[place])];
            const int money = prize(cup, static_cast<int>(place));
            p.gain += kPlacePoints[place];
            p.prize += money;
            p.points += kPlacePoints[place];
            p.credits += money;
        }
        if (cup.current + 1 == static_cast<int>(cup.tracks.size())) {
            order = sort_cup(cup, compare_points);
            for (int i = 0; i < 3 && i < static_cast<int>(order.size()); i++)
                cup.players[static_cast<std::size_t>(order[static_cast<std::size_t>(i)])].credits += prize(cup, -1 - i);
        }
        for (CupPlayer& p : cup.players) p.credits = std::min(p.credits, 99999);
    } else {
        const std::vector<int> order = sort_cup(cup, compare_times);
        CupPlayer& fastest = cup.players[static_cast<std::size_t>(order[0])];
        fastest.gain += 3;
        fastest.points += 3;
    }
    profile.credits = cup.players[0].credits;
    if (!cup.in_heats) draw_heats(cup);
}

}  // namespace funk
