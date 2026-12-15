// the screen with the results of a race
#include "menus/screens.h"
#include "menus/vdraw.h"

#include "chaos/misc/random.h"
#include "sim/messages.h"
#include "sim/players.h"
#include "sim/race.h"
#include "sim/track.h"
#include "sim/view.h"

#include <stdio.h>
#include <string.h>

extern Race g_race;
extern Vehicles g_vehicles;

typedef int(__fastcall* CompareEntries)(PlayerEntry* p_a, PlayerEntry* p_b);
void __fastcall SortEntries(PlayerEntry** p_entries, int p_count, CompareEntries p_compare); // 0x427c70

// the object behind the track selection, not rebuilt yet
struct Unk0x010dac60 {
    void Unk0x00430300();

    int m_unk0x00;
};

extern Unk0x010dac60 g_unk0x010dac60;

// sounds that name the cup, indexed by the cup number 1 to 8
// GLOBAL: RCRACERS 0x0046358c
extern const int g_cupSounds[9] = {0, 0xcd1, 0xcd2, 0xcd3, 0xcd4, 0xcd5, 0xcd6, 0xcd7, 0xcd8};

// one of them is played for the winner
// GLOBAL: RCRACERS 0x004635b0
extern const int g_winSounds[5] = {0xbbd, 0xbbe, 0xbbf, 0xbc0, 0xbc1};

// GLOBAL: RCRACERS 0x010dac34
int g_unk0x010dac34;

// GLOBAL: RCRACERS 0x010dac38
int g_resultSound;

// GLOBAL: RCRACERS 0x010dac3c
TBFont* g_resultTitleFont;

// GLOBAL: RCRACERS 0x010dac40
TBFont* g_resultFont;

// GLOBAL: RCRACERS 0x010dac44
TBFont* g_friendResultFont;

void __fastcall CloseRaceResults();
int __fastcall OnRaceResults(int p_id, int p_value);
void __fastcall DrawRaceResults(TBIButton* p_control);
int __fastcall GetViewPlace(View* p_view);
void __fastcall PlayCupSound();

// FUNCTION: RCRACERS 0x0042f040
void __fastcall ApplySoundSettings(Settings* p_settings)
{
    // empty functions are folded into one in the original, this one is listed as Messages::OnStep
    ((Messages*) &g_vehicles)->OnStep(*(const Message*) 0);
    StartMusic(0);
    ApplyMusicVolume(0);
}

// the best first: by m_unk0x24, then by the time
// FUNCTION: RCRACERS 0x0042f060
int __fastcall CompareViews(View* p_a, View* p_b)
{
    if (p_a->m_unk0x24 == p_b->m_unk0x24) {
        return p_a->m_unk0x20 - p_b->m_unk0x20;
    }

    return p_b->m_unk0x24 - p_a->m_unk0x24;
}

inline int SortViews(View** p_views)
{
    int count = 0;

    View* view = g_views.m_views;

    for (unsigned int i = 0; i < g_views.m_count; i++, view++) {
        p_views[count++] = view;
    }

    SortEntries((PlayerEntry**) p_views, count, (CompareEntries) CompareViews);
    return count;
}

// FUNCTION: RCRACERS 0x0042f080
void __fastcall PlayCupSound()
{
    StartSound(0xbc3, 0);

    for (int cup = 1; cup < 9; cup++) {
        if (_stricmp(GetCupName(cup), g_track.m_info.m_name) == 0) {
            StartSound(g_cupSounds[cup], 0);
            return;
        }
    }
}

// FUNCTION: RCRACERS 0x0042f0d0
void __fastcall SetupRaceResults(TBInterface* p_page)
{
    g_unk0x010dac34 = p_page->m_unk0x04;

    if (g_race.m_mode == 2) {
        PlayResultMusic();
        g_resultSound = 0;
    } else {
        int place = GetViewPlace(g_views.m_views);

        if (place == 1) {
            StopMusicTrack();
            g_resultSound = g_winSounds[g_random.Step() % 5];
            StartSound(g_resultSound, 0);
            PlayCupSound();
        } else if (place > 2) {
            StopMusicTrack();
            g_resultSound = 0xbc4;
            StartSound(0xbc4, 0);
        } else {
            g_resultSound = 0;
            PlayResultMusic();
        }
    }

    g_resultTitleFont = LoadFont("race_results1.tbf");
    g_resultFont = LoadFont("race_results2.tbf");
    g_friendResultFont = LoadFont("friend_results.tbf");
    SetHandlers(0x901, DrawRaceResults, 0, OnRaceResults);
}

// the place of the player, 1 is the first
// FUNCTION: RCRACERS 0x0042f1b0
int __fastcall GetViewPlace(View* p_view)
{
    View* views[4];
    int count = SortViews(views);

    int place = 4;

    for (int i = 0; i < count; i++) {
        if (views[i] == p_view) {
            place = i + 1;
            break;
        }
    }

    return place;
}

// FUNCTION: RCRACERS 0x0042f220
void __fastcall DrawRaceResults(TBIButton* p_control)
{
    p_control->Draw();

    View* views[4];
    int count = SortViews(views);

    g_vehicleDisplay.Open("results.rbx");

    for (int i = 0; i < count; i++) {
        View* view = views[i];
        g_vehicleDisplay.Load(i, (view->m_unk0x10 - 1) & 3, view->m_unk0x14, view->IsComputer());
    }

    char line[0x50];
    sprintf(line, "%s gewinnt auf dem", views[0]->m_name);
    {
        int x = (800 - g_resultTitleFont->GetWidth(line, -1, 1)) / 2;
        DrawRgbText(g_resultTitleFont, line, x, 0x7a, 0xffffff);
    }
    sprintf(line, "%s-Kurs!", g_track.m_info.m_title);
    {
        int x = (800 - g_resultTitleFont->GetWidth(line, -1, 1)) / 2;
        DrawRgbText(g_resultTitleFont, line, x, 0xa8, 0xffffff);
    }
    sprintf(line, "%s", "RENNERGEBNISSE");
    {
        int x = (800 - g_resultFont->GetWidth(line, -1, 1)) / 2;
        DrawRgbText(g_resultFont, line, x, 0xde, 0xa0a0a0);
    }

    int y = 0x10a;
    g_vehicleDisplay.Begin();

    for (int place = 0; place < count; y += 0x34, place++) {
        View* view = views[place];
        char value[0x50];
        char* out = value;

        switch (g_race.m_unk0x04) {
        default:
            sprintf(value, "%d points", view->m_unk0x20);
            break;
        case 0:
            out += sprintf(value, "%d - ", view->m_unk0x24);
        case 1: {
            unsigned int time = view->m_unk0x20;
            unsigned int hundredths = time % 60 * 100 / 60;
            unsigned int seconds = time / 60;
            unsigned int minutes = seconds / 60;
            seconds %= 60;

            if (minutes) {
                sprintf(out, "%d:%02d:%02d", minutes, seconds, hundredths);
            } else {
                sprintf(out, "%d:%02d", seconds, hundredths);
            }

            break;
        }
        }

        int color;

        if (view->IsComputer()) {
            color = 0xa0a0a0;
        } else {
            color = view->m_vehicle ? 0xffff : 0xffff00;
        }

        if (g_race.m_mode == 2) {
            g_vehicleDisplay.Draw(place, 0x5a, y + 0x1a);
            sprintf(line, "%d.", place + 1);
            DrawRgbText(g_friendResultFont, line, 0x8e, y, color);
            DrawRgbText(g_friendResultFont, view->m_name, 0xb2, y, color);
            DrawRgbText(g_friendResultFont, value, 0x174, y, color);

            if (view->IsHuman()) {
                g_profile.Load(view->m_vehicle + 1);
                sprintf(line, "Sieg: %d N-lagen: %d", g_profile.m_wins, g_profile.m_races - g_profile.m_wins);
                DrawRgbText(g_friendResultFont, line, 0x212, y, color);
            }
        } else {
            g_vehicleDisplay.Draw(place, 0x84, y + 0x1a);
            sprintf(line, "%d.", place + 1);
            DrawRgbText(g_resultFont, line, 0xac, y, color);
            DrawRgbText(g_resultFont, view->m_name, 0xe2, y, color);
            DrawRgbText(g_resultFont, value, 0x200, y, color);
        }
    }

    g_vehicleDisplay.End();
    p_control->m_redraw++;
}

// FUNCTION: RCRACERS 0x0042f650
int __fastcall OnRaceResults(int p_id, int p_value)
{
    switch (p_id) {
    case -2:
        if (g_resultSound && IsSoundIdle(g_resultSound)) {
            PlayResultMusic();
            g_resultSound = 0;
        }

        break;
    case -1:
    case 0x8fd:
        CloseRaceResults();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case 0x8ff:
        CloseRaceResults();
        PlayMenuMusic();
        g_unk0x010dac60.Unk0x00430300();
        break;
    case 0x8fe:
        CloseRaceResults();
        ShowTrackSelection();
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042f6f0
void __fastcall CloseRaceResults()
{
    g_resultTitleFont->Release();
    g_resultFont->Release();
    g_friendResultFont->Release();
    StopAllSounds();
    g_vehicleDisplay.Close();
}

// FUNCTION: RCRACERS 0x0042f720
void __fastcall ShowRaceResults()
{
    if (g_race.m_mode == 4) {
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        return;
    }

    if (g_race.m_mode == 1) {
        g_profile.m_cup.Evaluate();
        return;
    }

    if (g_race.m_mode == 2) {
        View* view = g_views.m_views;

        for (int i = 0; i < 2; i++, view++) {
            int number = view->m_vehicle + 1;
            g_profile.Load(number);
            g_profile.m_races++;

            if (GetViewPlace(view) == 1) {
                g_profile.m_wins++;
            }

            g_profile.Save(number);
        }
    }

    OpenMenu("race_results.tbi", OnRaceResults, (MenuSetup) SetupRaceResults, &g_unk0x0046ff80);
}
