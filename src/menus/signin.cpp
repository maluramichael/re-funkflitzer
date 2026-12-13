// the way from the menu to the race, the original is menus/Signin.cpp
#include "menus/screens.h"
#include "menus/signin.h"

#include "chaos/common.h"
#include "chaos/io/inifile.h"
#include "chaos/misc/random.h"
#include "shell/library.h"
#include "sim/opponent.h"
#include "sim/players.h"
#include "sim/race.h"
#include "sim/track.h"
#include "sim/view.h"

#include <stdlib.h>
#include <string.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\menus\\Signin.cpp"

extern IniFile g_gameIni;
extern Race g_race;
extern int g_computerVehicle;
extern int g_computerOpponents;
extern int g_computerOpponentsM;

typedef int(__fastcall* CompareEntries)(PlayerEntry* p_a, PlayerEntry* p_b);
void __fastcall SortEntries(PlayerEntry** p_entries, int p_count, CompareEntries p_compare); // 0x427c70
void __fastcall LoadUpgrades(const char* p_name, int* p_levels, int p_normal);               // 0x41d4b0

bool AskContinueCup();                                   // 0x4288e0
int __fastcall CompareOpponents(Opponent* p_a, Opponent* p_b);
int __fastcall OnTrackSelect(int p_id, int p_value);     // 0x430cc0
void __fastcall SetupTrackSelect(TBInterface* p_page);   // 0x430860
int __fastcall OnEnterName(int p_id, int p_value);       // 0x42bb90, not rebuilt yet
void __fastcall SetupEnterName(TBInterface* p_page);     // 0x42b7e0, not rebuilt yet
void __fastcall OpenCircuitSignIn();                     // 0x429e10, not rebuilt yet
void __fastcall OpenCircuitSelection();                  // 0x428f50, not rebuilt yet
void __fastcall OpenUpgradeShop();                          // 0x431b40, not rebuilt yet
void __fastcall OpenGarage();                            // 0x4322e0, not rebuilt yet


// GLOBAL: RCRACERS 0x010dac60
Unk0x010dac60 g_unk0x010dac60;

// the keys of the upgrades in the .ini of the game
// GLOBAL: RCRACERS 0x0046b518
const char* g_upgradeKeys[3] = {
    "MinTires", "MinShocks", "MinMotor"};

inline int Limit(int p_value, int p_min, int p_max)
{
    return p_value >= p_max ? p_max : p_value <= p_min ? p_min : p_value;
}

inline unsigned int RandomIndex(unsigned int p_count)
{
    return g_random.Step() % p_count;
}

// FUNCTION: RCRACERS 0x00430000
void StartLoading()
{
    g_views.Clear();
    g_profile.SetDefaultName(0);
    g_views.Add(g_profile.m_name, 1, 1, 1);
}

// the views of a race: the humans, then computer players up to the chosen number
// FUNCTION: RCRACERS 0x00430030
void __fastcall ShowTrackSelection()
{
    int difficulty = 1;
    g_views.Clear();

    for (unsigned int i = 1; i <= g_unk0x010dac60.m_players; i++) {
        g_profile.Load(i);
        g_views.Add(g_profile.m_name, g_profile.m_car, g_profile.m_colors[g_profile.m_car - 1], g_profile.m_difficulty);

        if (!g_profile.m_difficulty) {
            difficulty = 0;
        }
    }

    if (g_unk0x010dac60.m_players == 1 || g_computerOpponentsM) {
        int count = Limit(g_computerOpponents, 0, 3);

        if (!g_race.m_mode && !difficulty && g_computerVehicle == 4) {
            g_profile.Load(1);
            Opponent* opponents[15];

            for (int j = 0; j < 15; j++) {
                opponents[j] = &g_opponents[j];
            }

            SortEntries((PlayerEntry**) opponents, 15, (CompareEntries) CompareOpponents);

            for (int k = 0; k < count; k++) {
                View* view = g_views.Add(opponents[k]->m_name, opponents[k]->m_car, opponents[k]->m_color, 0);

                if (view) {
                    view->m_flags |= 2;
                }
            }
        } else {
            for (int k = 0; k < count; k++) {
                int tries = 0;
                Opponent* opponent = 0;

                while (!opponent && ++tries <= 1000) {
                    opponent = &g_opponents[g_random.Step() % 15];

                    if (g_computerVehicle < 4 && opponent->m_car != g_computerVehicle + 1) {
                        opponent = 0;
                    }

                    for (unsigned int n = 0; opponent && n < g_views.m_count; n++) {
                        if (_stricmp(g_views.m_views[n].m_name, opponent->m_name) == 0) {
                            opponent = 0;
                        }
                    }
                }

                if (opponent) {
                    View* view = g_views.Add(opponent->m_name, opponent->m_car, opponent->m_color, difficulty);

                    if (view) {
                        view->m_flags |= 2;
                    }
                }
            }
        }
    }

    // the order on the start grid
    unsigned int place = RandomIndex(g_views.m_count);

    for (unsigned int v = 0; v < g_views.m_count; v++) {
        g_views.m_views[v].m_number = place;
        place = (place + 1) % g_views.m_count;
    }

    g_race.Start();
}

// the one whose upgrades are closer to those of the player comes later
// FUNCTION: RCRACERS 0x00430260
int __fastcall CompareOpponents(Opponent* p_a, Opponent* p_b)
{
    int levelsA[3];
    int levelsB[3];
    LoadUpgrades(p_a->m_name, levelsA, g_profile.m_difficulty);
    LoadUpgrades(p_b->m_name, levelsB, g_profile.m_difficulty);

    int sumA = 0;
    int sumB = 0;

    for (int i = 0; i < 3; i++) {
        int level = g_profile.m_levels[g_profile.m_car - 1][i];
        int minimum = g_gameIni.GetInt("RaceComputer", g_upgradeKeys[i], 2);

        if (minimum >= 4) {
            minimum = 4;
        } else if (minimum <= 0) {
            minimum = 0;
        }

        if (level < minimum) {
            level = minimum;
        }

        sumA += abs(levelsA[i] - level);
        sumB += abs(levelsB[i] - level);
    }

    return sumA - sumB;
}

// FUNCTION: RCRACERS 0x00430300
void Unk0x010dac60::Unk0x00430300()
{
    if (g_race.m_mode != 1 && m_players > 0) {
        OpenMenu("track_select.tbi", OnTrackSelect, (MenuSetup) SetupTrackSelect, &g_unk0x0046ff80);
    } else {
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
    }
}

// FUNCTION: RCRACERS 0x00430350
void Unk0x010dac60::Unk0x00430350(int p_mode, int p_players)
{
    g_race.m_mode = p_mode;

    switch (p_mode) {
    case 4:
        m_players = 0;
        m_player = 0;
        StartDemo();
        break;
    case 0:
    case 2:
        m_player = 1;
        m_players = p_players;
        OpenMenu("enter_name.tbi", OnEnterName, (MenuSetup) SetupEnterName, &g_unk0x0046ff80);
        break;
    case 1:
        m_players = 1;
        m_player = 1;
        OpenCircuitSignIn();
        break;
    }
}

// four computer players on a random track of the super cup
// FUNCTION: RCRACERS 0x004303d0
void Unk0x010dac60::StartDemo()
{
    ScriptInfo* info = g_superTracks.Get(RandomIndex(g_superTracks.GetCount()));
    g_track.SetInfo(info);
    g_views.Clear();

    for (int i = 0; i < 4; i++) {
        int tries = 0;
        Opponent* opponent = 0;

        while (!opponent && ++tries <= 1000) {
            opponent = &g_opponents[g_random.Step() % 15];

            for (unsigned int n = 0; opponent && n < g_views.m_count; n++) {
                if (_stricmp(g_views.m_views[n].m_name, opponent->m_name) == 0) {
                    opponent = 0;
                }
            }
        }

        if (opponent) {
            View* view = g_views.Add(opponent->m_name, opponent->m_car, opponent->m_color, 1);

            if (view) {
                view->m_flags |= 2;
            }
        }
    }

    g_race.Start();
}

// FUNCTION: RCRACERS 0x004304c0
void Unk0x010dac60::GoBack(int p_stage)
{
    switch (p_stage) {
    case 0:
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case 1:
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case 2:
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case 3:
        switch (g_race.m_mode) {
        case 1:
            OpenCircuitSelection();
            break;
        case 0:
        case 2:
            OpenMenu("track_select.tbi", OnTrackSelect, (MenuSetup) SetupTrackSelect, &g_unk0x0046ff80);
            break;
        }
        break;
    default:
        Assert(SOURCE_FILE, 326, "unknown stage", 1);
    }
}

// FUNCTION: RCRACERS 0x00430550
void Unk0x010dac60::GoOn(int p_stage)
{
    switch (p_stage) {
    case 0:
        switch (g_race.m_mode) {
        case 2: {
            for (int i = 1; i <= 2; i++) {
                g_profile.Load(i);
                g_profile.m_races = 0;
                g_profile.m_wins = 0;
                g_profile.Save(i);
            }

            OpenMenu("track_select.tbi", OnTrackSelect, (MenuSetup) SetupTrackSelect, &g_unk0x0046ff80);
            break;
        }
        case 1:
            g_profile.Load(1);

            if (g_players.m_active && AskContinueCup()) {
                if (g_players.m_inHeats) {
                    OpenMenu("heat_results.tbi", OnQualifyingResults, (MenuSetup) SetupQualifyingResults,
                             &g_unk0x0046ff80);
                } else {
                    OpenUpgradeShop();
                }
            } else {
                OpenCircuitSelection();
            }

            break;
        case 0:
            OpenMenu("track_select.tbi", OnTrackSelect, (MenuSetup) SetupTrackSelect, &g_unk0x0046ff80);
            break;
        }
        break;
    case 1:
    case 2:
        m_player = 1;
        OpenGarage();
        break;
    case 3:
        switch (g_race.m_mode) {
        case 2:
            OpenRaceSetup();
            break;
        case 1:
            g_players.m_entries[0].m_car = g_profile.m_car;
            g_players.m_entries[0].m_color = g_profile.m_colors[g_profile.m_car - 1];
            g_profile.Save(1);
            OpenUpgradeShop();
            break;
        case 0:
            ShowTrackSelection();
            break;
        }
        break;
    default:
        Assert(SOURCE_FILE, 424, "unknown stage", 1);
    }
}
