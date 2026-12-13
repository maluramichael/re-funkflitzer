// the players of a cup and the order of its races
#include "chaos/io/inifile.h"
#include "chaos/misc/random.h"
#include "menus/tracklist.h"
#include "sim/players.h"
#include "sim/race.h"
#include "sim/track.h"
#include "sim/view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern IniFile g_gameIni;
extern Race g_race;
extern int g_lapCount;
void __fastcall LoadUpgrades(const char* p_name, int* p_levels, int p_normal); // 0x41d4b0

typedef int(__fastcall* CompareEntries)(PlayerEntry* p_a, PlayerEntry* p_b);

// the computer players
struct Opponent {
    char m_name[0x0c];
    int m_car;
    int m_color;
};

// GLOBAL: RCRACERS 0x0046a5f8
Opponent g_opponents[15] = {
    {"Servo", 1, 1},     {"Ace", 1, 2},   {"Rayla", 1, 3},   {"Flash", 1, 4},     {"Ski", 2, 1},
    {"Tony", 2, 2},      {"Sarge", 2, 3}, {"Racer XXL", 3, 1}, {"Cameron", 3, 2}, {"Turlo", 3, 3},
    {"CyberFish", 3, 4}, {"Jaz", 4, 1},   {"Herb", 4, 2},    {"Endo", 4, 3},      {"Louie", 4, 4}};

// by cup: the places 1 to 16 of a heat, then 1 to 3 of the cup
// GLOBAL: RCRACERS 0x00463278
extern const int g_prizes[4][19] = {
    {1250, 1100, 1000, 900, 1000, 850, 750, 700, 750, 600, 500, 400, 500, 350, 250, 150, 1500, 1200, 1000},
    {1250, 1100, 1000, 900, 1000, 850, 750, 700, 750, 600, 500, 400, 500, 350, 250, 150, 2500, 1500, 1000},
    {1250, 1100, 1000, 900, 1000, 850, 750, 700, 750, 600, 500, 400, 500, 350, 250, 150, 4500, 2500, 1500},
    {1250, 1100, 1000, 900, 1000, 850, 750, 700, 750, 600, 500, 400, 500, 350, 250, 150, 2500, 1500, 1000}};

// GLOBAL: RCRACERS 0x004633a8
extern const int g_placePoints[16] = {20, 17, 15, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};

// GLOBAL: RCRACERS 0x00468dec
char* g_heatNames[4] = {"A-HAUPT", "B-HAUPT", "C-HAUPT", "D-HAUPT"};

// GLOBAL: RCRACERS 0x0046a724
char* g_trackListNames[4] = {"Amateurstrecken", "Profistrecken", "Super-Strecke", "Zufallsstrecke"};

// defined in stubs.cpp, the texts are not copied
extern char* g_trackListTexts[4]; // 0x46a734

// GLOBAL: RCRACERS 0x010d9218
Players g_players;

// GLOBAL: RCRACERS 0x010d91b0
Profile g_profile;

// bubble sort, the smallest first
// FUNCTION: RCRACERS 0x00427c70
void __fastcall SortEntries(PlayerEntry** p_entries, int p_count, CompareEntries p_compare)
{
    for (int i = p_count - 1; i >= 0; i--) {
        for (int j = 1; j <= i; j++) {
            if (p_compare(p_entries[j - 1], p_entries[j]) > 0) {
                PlayerEntry* entry = p_entries[j - 1];
                p_entries[j - 1] = p_entries[j];
                p_entries[j] = entry;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00427cb0
void Players::SetupTrack()
{
    g_track.SetInfo(&m_tracks[m_current]);
}

// the most points first
// FUNCTION: RCRACERS 0x00427cd0
int __fastcall ComparePoints(PlayerEntry* p_a, PlayerEntry* p_b)
{
    return p_b->m_points - p_a->m_points;
}

// the most laps first, then the shortest time
// FUNCTION: RCRACERS 0x00427ce0
int __fastcall CompareTimes(PlayerEntry* p_a, PlayerEntry* p_b)
{
    if (p_a->m_laps == p_b->m_laps) {
        return p_a->m_time - p_b->m_time;
    }

    return p_b->m_laps - p_a->m_laps;
}

// FUNCTION: RCRACERS 0x00427d00
int __fastcall CompareHeats(PlayerEntry* p_a, PlayerEntry* p_b)
{
    if (p_a->m_heat == p_b->m_heat) {
        if (p_a->m_laps == p_b->m_laps) {
            return p_a->m_time - p_b->m_time;
        }

        return p_b->m_laps - p_a->m_laps;
    }

    return p_a->m_heat - p_b->m_heat;
}

// FUNCTION: RCRACERS 0x00427d30
void Players::SetupViews()
{
    g_views.Clear();

    for (int i = 0; i < m_count; i++) {
        if (m_entries[i].m_heat == m_entries[0].m_heat) {
            View* view = g_views.Add(m_entries[i].m_name, m_entries[i].m_car, m_entries[i].m_color,
                                     g_profile.m_difficulty);

            if (view) {
                view->m_number = m_entries[i].m_position;

                if (i > 0) {
                    view->m_flags |= 2;
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00427da0
void Players::Add(const char* p_name, int p_car, int p_color)
{
    if (m_count < 16) {
        PlayerEntry* entry = &m_entries[m_count++];

        strncpy(entry->m_name, p_name, 11);
        entry->m_car = p_car;
        entry->m_color = p_color;
    }
}

// FUNCTION: RCRACERS 0x00427df0
bool Players::Begin(int p_mode, TrackList* p_list)
{
    g_profile.Load(1);
    memset(this, 0, sizeof(*this));

    if (p_list && p_list->Select(m_tracks, &m_trackCount)) {
        m_active = 1;
        m_mode = p_mode;
        Add(g_profile.m_name, g_profile.m_car, g_profile.m_colors[g_profile.m_car - 1]);
        m_entries[0].m_credits = g_profile.m_credits;

        Opponent* opponent = g_opponents;

        for (int i = 0; i < 15; i++, opponent++) {
            Add(opponent->m_name, opponent->m_car, opponent->m_color);
        }

        StartTrack(0);
        g_profile.Save(1);
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00427eb0
void Players::Clear()
{
    memset(this, 0, sizeof(*this));
    m_active = 0;
    g_profile.Save(1);
}

// FUNCTION: RCRACERS 0x00427ed0
void Players::StartTrack(int p_track)
{
    PlayerEntry* order[16];

    m_current = p_track;
    m_inHeats = 0;

    if (!g_profile.m_difficulty) {
        // the first heat gets those whose cars are upgraded most like the one of the player
        for (int i = 0; i < m_count; i++) {
            PlayerEntry* entry = &m_entries[i];

            order[i] = entry;
            entry->m_heat = 0;
            entry->m_time = 0;
            entry->m_laps = 0;

            if (i > 0) {
                int levels[3];
                int* mine = g_profile.m_levels[g_profile.m_car - 1];

                LoadUpgrades(entry->m_name, levels, g_profile.m_difficulty);

                for (int k = 0; k < 3; k++) {
                    entry->m_time += abs(levels[k] - mine[k]);
                }
            }
        }

        SortEntries(order, m_count, CompareTimes);

        for (int first = 0; first < 4; first++) {
            order[first]->m_heat = 1;
        }

        for (int next = 4; next < m_count; next++) {
            int range = m_count - next;
            int pick = g_random.Step() % range;
            int found = 0;

            for (int j = 0; j < m_count; j++) {
                if (!m_entries[j].m_heat) {
                    if (found == pick) {
                        m_entries[j].m_heat = 1;
                        order[next] = &m_entries[j];
                        break;
                    }

                    found++;
                }
            }
        }
    } else {
        for (int i = 0; i < m_count; i++) {
            m_entries[i].m_heat = 0;
        }

        for (int next = 0; next < m_count; next++) {
            int range = m_count - next;
            int pick = g_random.Step() % range;
            int found = 0;

            for (int j = 0; j < m_count; j++) {
                if (!m_entries[j].m_heat) {
                    if (found == pick) {
                        m_entries[j].m_heat = 1;
                        order[next] = &m_entries[j];
                        break;
                    }

                    found++;
                }
            }
        }
    }

    for (int place = 0; place < m_count; place++) {
        order[place]->m_heat = place / 4;
        order[place]->m_position = place % 4;
        order[place]->m_time = 0;
        order[place]->m_laps = 0;
    }

    g_profile.Save(1);
}

// FUNCTION: RCRACERS 0x00428170
bool Players::NextTrack()
{
    int next = m_current + 1;

    if (next < m_trackCount) {
        StartTrack(next);
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00428190
void Players::DrawHeats()
{
    PlayerEntry* order[16];

    m_inHeats = 1;

    for (int i = 0; i < m_count; i++) {
        order[i] = &m_entries[i];
    }

    SortEntries(order, m_count, CompareTimes);

    for (int place = 0; place < m_count; place++) {
        order[place]->m_heat = place / 4;
        order[place]->m_position = place % 4;
    }

    g_profile.Save(1);
}

// FUNCTION: RCRACERS 0x00428230
int Players::GetPrize(int p_place)
{
    if (p_place >= -3 && p_place < 16) {
        if (p_place < 0) {
            p_place = 15 - p_place;
        }

        return g_prizes[m_mode][p_place];
    }

    return 0;
}

// the frames of one lap of a computer player, from the three times of the track
inline int LapTime(int p_difficulty, const float& p_best, const float& p_middle, const float& p_worst)
{
    int first = g_random.Step() % 1001;
    int random = g_random.Step() % 1001 + first;
    float seconds;

    if (!p_difficulty) {
        if (random <= 1000) {
            seconds = (p_middle - p_best) * random * 0.001f + p_best;
        } else {
            random -= 1000;
            seconds = (p_worst - p_middle) * random * 0.001f + p_middle;
        }
    } else {
        if (random <= 1500) {
            seconds = (p_middle - p_best) * random * (1.0f / 1500.0f) + p_best;
        } else {
            random -= 1500;
            seconds = (p_worst - p_middle) * random * 0.002f + p_middle;
        }
    }

    return (int) (seconds * 60.0f);
}

// FUNCTION: RCRACERS 0x00428270
void Players::Evaluate()
{
    int difficulty = g_profile.m_difficulty;
    PlayerEntry* order[16];
    int view = 0;

    for (int i = 0; i < m_count; i++) {
        PlayerEntry* entry = &m_entries[i];

        entry->m_prize = 0;
        entry->m_gain = 0;
        entry->m_time = 0;
        entry->m_laps = 0;

        if (entry->m_heat == m_entries[0].m_heat) {
            // the own heat has driven, its times are in the views
            View* own = &g_views.m_views[view++];

            _stricmp(own->m_name, entry->m_name);
            entry->m_time = own->m_unk0x20;
            entry->m_laps = own->m_unk0x24;
        } else {
            char key[0x28];
            char value[0x50];
            float best;
            float middle;
            float worst;

            if (!difficulty) {
                sprintf(key, "EASY%s", entry->m_name);
            } else {
                sprintf(key, "HARD%s", entry->m_name);
            }

            g_gameIni.GetString(g_track.m_info.m_name, key, value, sizeof(value), "");

            if (sscanf(value, "%f,%f,%f", &best, &middle, &worst) != 3) {
                g_gameIni.GetString(g_track.m_info.m_name, "Default", value, sizeof(value), "");

                if (sscanf(value, "%f,%f,%f", &best, &middle, &worst) != 3) {
                    best = 59.0f;
                    middle = 69.0f;
                    worst = 79.0f;
                }
            }

            entry->m_time = 0;
            entry->m_laps = 0;

            if (g_race.m_unk0x04 == 1) {
                entry->m_laps = g_race.m_laps;

                for (int lap = 0; lap < g_race.m_laps; lap++) {
                    entry->m_time += LapTime(difficulty, best, middle, worst);
                }
            } else if (g_race.m_unk0x04 == 0) {
                while (entry->m_time < g_race.m_time) {
                    entry->m_time += LapTime(difficulty, best, middle, worst);
                    entry->m_laps++;
                }
            }
        }

        order[i] = entry;
    }

    if (m_inHeats) {
        SortEntries(order, m_count, CompareHeats);

        for (int place = 0; place < m_count; place++) {
            int prize = GetPrize(place);

            order[place]->m_gain += g_placePoints[place];
            order[place]->m_prize += prize;
            order[place]->m_points += g_placePoints[place];
            order[place]->m_credits += prize;
        }

        if (m_current + 1 == m_trackCount) {
            SortEntries(order, m_count, ComparePoints);
            order[0]->m_credits += GetPrize(-1);
            order[1]->m_credits += GetPrize(-2);
            order[2]->m_credits += GetPrize(-3);
        }

        for (int j = 0; j < m_count; j++) {
            if (order[j]->m_credits > 99999) {
                order[j]->m_credits = 99999;
            }
        }
    } else {
        SortEntries(order, m_count, CompareTimes);
        order[0]->m_gain += 3;
        order[0]->m_points += 3;
    }

    g_profile.m_credits = m_entries[0].m_credits;
    g_profile.Save(1);

    if (m_inHeats) {
        OpenMenu("heat_results.tbi", OnHeatResults, (MenuSetup) SetupHeatResults, &g_unk0x0046ff80);
    } else {
        DrawHeats();
        OpenMenu("heat_results.tbi", OnQualifyingResults, (MenuSetup) SetupQualifyingResults, &g_unk0x0046ff80);
    }
}

// FUNCTION: RCRACERS 0x00428790
const char* Players::GetName()
{
    if (m_inHeats) {
        return g_heatNames[m_entries[0].m_heat & 3];
    }

    return "QUALIFIZIERUNG";
}

// FUNCTION: RCRACERS 0x004287c0
int Players::GetLaps()
{
    if (m_inHeats) {
        return g_lapCount;
    }

    int laps = g_lapCount * 6 / 10;

    if (laps < 1) {
        return 1;
    }

    return laps;
}

// FUNCTION: RCRACERS 0x00428800
char* __fastcall GetTrackListName(int p_list)
{
    return g_trackListNames[p_list];
}

// FUNCTION: RCRACERS 0x00428810
char* __fastcall GetTrackListText(int p_list)
{
    return g_trackListTexts[p_list];
}
