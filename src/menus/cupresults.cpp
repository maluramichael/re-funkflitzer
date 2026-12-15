// the result lists of a cup: qualifying, ranking, heats, final and the reward
#include "menus/screens.h"
#include "menus/settings.h"

#include "chaos/common.h"
#include "shell/scrollbar.h"
#include "sim/players.h"
#include "sim/race.h"
#include "sim/sounds.h"
#include "sim/track.h"

#include <stdio.h>

extern Race g_race;           // 0x10d1be0
extern char* g_heatNames[4];  // 0x468dec

typedef int(__fastcall* CompareEntries)(PlayerEntry* p_a, PlayerEntry* p_b);
void __fastcall SortEntries(PlayerEntry** p_entries, int p_count, CompareEntries p_compare); // 0x427c70
int __fastcall ComparePoints(PlayerEntry* p_a, PlayerEntry* p_b);                           // 0x427cd0
int __fastcall CompareTimes(PlayerEntry* p_a, PlayerEntry* p_b);                            // 0x427ce0
int __fastcall CompareHeats(PlayerEntry* p_a, PlayerEntry* p_b);                            // 0x427d00
char* __fastcall GetTrackListName(int p_list);                                              // 0x428800
char* __fastcall ToUpper(char* p_string);                                                   // 0x404990
void __fastcall PlayCupSound();                                                             // 0x42f080
void __fastcall OpenUpgradeShop();                                                          // 0x431b40

// the pictures behind the stages of the cup: four of the qualifying, four of the heats
// GLOBAL: RCRACERS 0x00463480
extern const int g_stageButtons[8] = {0x89b, 0x89c, 0x89d, 0x89e, 0x89f, 0x8a0, 0x8a1, 0x8a2};

// of the name of the first three of a cup
// GLOBAL: RCRACERS 0x004634a0
extern const int g_rewardColors[3] = {0xe, 0xf, 0xd};

// by cup
// GLOBAL: RCRACERS 0x004634ac
extern const int g_cupWinSounds[4] = {0xcda, 0xcdb, 0xcd9, 0xcdc};

// GLOBAL: RCRACERS 0x010d9164
int g_heatResultsPage;

// GLOBAL: RCRACERS 0x010d9168
TBFont* g_heatTitleFont;

// GLOBAL: RCRACERS 0x010d916c
TBFont* g_heatFont;

// GLOBAL: RCRACERS 0x010d9170
int g_finalSound;

// GLOBAL: RCRACERS 0x010d9174
int g_qualifyingPage;

// GLOBAL: RCRACERS 0x010d9178
int g_rewardPage;

// GLOBAL: RCRACERS 0x010d917c
int g_finalPage;

// GLOBAL: RCRACERS 0x010d9180
int g_rankingPage;

// GLOBAL: RCRACERS 0x010d9184
int g_rewardSound;

// GLOBAL: RCRACERS 0x010d9188
TBFont* g_rankingTitleFont;

// GLOBAL: RCRACERS 0x010d918c
TBFont* g_rankingFont;

// GLOBAL: RCRACERS 0x010d9190
TBFont* g_qualifyingTitleFont;

// GLOBAL: RCRACERS 0x010d9194
TBFont* g_qualifyingFont;

// GLOBAL: RCRACERS 0x010d9198
TBFont* g_finalTitleFont;

// GLOBAL: RCRACERS 0x010d919c
TBFont* g_finalFont;

// GLOBAL: RCRACERS 0x010d91a0
TBFont* g_rewardFont;

void __fastcall DrawHeatTitle(TBIButton* p_control);
void __fastcall DrawHeatHeader(TBIButton* p_control);
void __fastcall DrawHeatList(TBIButton* p_control);
void __fastcall CloseHeatResults();
void __fastcall DrawRankingTitle(TBIButton* p_control);
void __fastcall DrawRankingList(TBIButton* p_control);
void __fastcall ShowCupStages();
int __fastcall OnRanking(int p_id, int p_value);
void __fastcall CloseRanking();
void __fastcall DrawQualifyingHeader(TBIButton* p_control);
void __fastcall DrawQualifyingTitle(TBIButton* p_control);
void __fastcall DrawQualifyingList(TBIButton* p_control);
void __fastcall CloseQualifyingResults();
void __fastcall SetupFinalResults(TBInterface* p_page);
void __fastcall DrawFinalTitle(TBIButton* p_control);
void __fastcall DrawFinalHeader(TBIButton* p_control);
void __fastcall DrawFinalList(TBIButton* p_control);
int __fastcall OnFinalResults(int p_id, int p_value);
void __fastcall CloseFinalResults();
void __fastcall SetupCupReward(TBInterface* p_page);
void __fastcall DrawCupReward(TBIButton* p_control);
int __fastcall OnCupReward(int p_id, int p_value);
void __fastcall CloseCupReward();

inline TBBuffer* ScreenBuffer()
{
    return (TBBuffer*) g_winBuffer;
}

// all players of the cup, sorted
inline int SortPlayers(PlayerEntry** p_entries, CompareEntries p_compare)
{
    int count = 0;
    PlayerEntry* entry = g_profile.m_cup.m_entries;

    for (int i = 0; i < g_profile.m_cup.m_count; i++, entry++) {
        p_entries[count++] = entry;
    }

    SortEntries(p_entries, count, p_compare);
    return count;
}

// where the player is in a sorted list
inline int FindOwnEntry(PlayerEntry** p_entries, int p_count)
{
    int place = 0;

    for (int i = 0; i < p_count; i++) {
        if (p_entries[i] == &g_profile.m_cup.m_entries[0]) {
            place = i;
            break;
        }
    }

    return place;
}

inline int ClampRow(int p_row, int p_count)
{
    if (p_row >= p_count) {
        return p_count;
    }

    return p_row > 0 ? p_row : 0;
}

// p_text in the middle of the control
inline void DrawTitle(TBFont*& p_font, const char* p_text, TBIButton* p_control)
{
    int x = (p_control->m_width - p_font->GetWidth(p_text, -1, 1)) / 2 + p_control->m_x;
    int y = (p_control->m_height - p_font->GetHeight(p_text, -1)) / 2 + p_control->m_y;
    DrawRgbText(p_font, p_text, x, y, 0xffffff);
}

// 0 = not driven yet, 1 = still to come, 2 = the one that is next
inline int GetStageState(int p_stage)
{
    int state = 0;

    if (p_stage > g_profile.m_cup.m_current) {
        state = 1;
    } else if (p_stage == g_profile.m_cup.m_current) {
        state = 2;
    }

    return state;
}

// FUNCTION: RCRACERS 0x0042bcd0
void __fastcall SetupHeatResults(TBInterface* p_page)
{
    PlayResultMusic();
    g_heatResultsPage = p_page->m_unk0x04;
    g_heatTitleFont = LoadFont("heat_results1.tbf");
    g_heatFont = LoadFont("heat_results2.tbf");
    SetHandlers(0x76c, DrawHeatHeader, 0, OnHeatResults);
    SetButtonFrame(0x76f, g_profile.m_cup.m_mode);
    SetHandlers(0x76f, DrawHeatTitle, 0, OnHeatResults);
    SetHandlers(0x770, DrawHeatList, 0, OnHeatResults);
    g_profile.m_cup.SetupTrack();
    SetScrollBarRange(0x771, 0, 0x13, 5);

    PlayerEntry* entries[16];
    SortPlayers(entries, CompareHeats);
    int place = FindOwnEntry(entries, g_profile.m_cup.m_count);

    if (!place) {
        PlayCupSound();
    }

    SetScrollBarValue(0x771, place / 4 * 5);
    SetScrollBarTarget(0x771, 0x770);
    SetControlFlags(0xc, 0x76e, 0);
}

// FUNCTION: RCRACERS 0x0042be10
void __fastcall DrawHeatTitle(TBIButton* p_control)
{
    p_control->Draw();

    char title[0x50];
    sprintf(title, "%s - %s", g_track.m_info.m_title, "HAUPTERGEBNISSE");
    ToUpper(title);
    DrawTitle(g_heatTitleFont, title, p_control);
}

// FUNCTION: RCRACERS 0x0042beb0
void __fastcall DrawHeatHeader(TBIButton* p_control)
{
    p_control->Draw();
    DrawRgbText(g_heatFont, "NAME", 0x87, 0xa3, 0xff00);

    if (g_prefs.m_raceType == 1) {
        DrawRgbText(g_heatFont, Format("%s-%s", "RUNDEN", "ZEIT"), 0x133, 0xa3, 0xff00);
    } else {
        DrawRgbText(g_heatFont, "ZEIT", 0x147, 0xa3, 0xff00);
    }

    DrawRgbText(g_heatFont, "PUNKTE", 0x1c9, 0xa3, 0xff00);
    DrawRgbText(g_heatFont, "PR\xc4MIE", 0x241, 0xa3, 0xff00);
}

// FUNCTION: RCRACERS 0x0042bf60
void __fastcall DrawHeatList(TBIButton* p_control)
{
    p_control->Draw();

    TBPaletteSearch* palette = p_control->m_surface->m_palette;
    PALETTEENTRY fill = {0, 0x24, 0, 0};
    PALETTEENTRY header = {0, 0x30, 0, 0};
    PALETTEENTRY border = {0, 0xff, 0, 0};
    int fillColor = palette->FindNearest(&fill, 10, 0xec);
    int headerColor = palette->FindNearest(&header, 10, 0xec);
    int borderColor = palette->FindNearest(&border, 10, 0xec);

    p_control->m_surface->SetColor(fillColor);
    p_control->m_surface->SetMode(8);
    p_control->m_surface->DrawRect(p_control);
    p_control->m_surface->AddClip(p_control, 0);

    PlayerEntry* entries[16];
    SortPlayers(entries, CompareHeats);

    int y = p_control->m_y + 2;
    int first = GetScrollBarValue(0x771);
    int last = ClampRow(first + 9, 20);

    for (int i = first; i < last; y += 0x1c, i++) {
        int rank = i % 5;

        if (rank == 0) {
            TBRect rect(p_control->m_x, y, p_control->m_width, 0x19);
            p_control->m_surface->SetColor(headerColor);
            p_control->m_surface->SetMode(8);
            p_control->m_surface->DrawRect(&rect);
            p_control->m_surface->SetColor(borderColor);
            g_heatFont->DrawString(p_control->m_surface, g_heatNames[i / 5 & 3], p_control->m_x + 4, y, -1);
        } else {
            PlayerEntry* entry = entries[i / 5 * 4 + rank - 1];
            int color = 0xff00;

            if (entry == &g_profile.m_cup.m_entries[0]) {
                color = 0xffffff;
            }

            char line[0x50];
            sprintf(line, "%d.", rank);
            DrawRgbText(g_heatFont, line, p_control->m_x + 4, y, color);
            DrawRgbText(g_heatFont, entry->m_name, p_control->m_x + 0x1c, y, color);

            char value[0x50];
            char* out = value;

            if (g_prefs.m_raceType == 1) {
                out += sprintf(value, "%d - ", entry->m_laps);
            }

            unsigned int time = entry->m_time;
            unsigned int hundredths = time % 60 * 100 / 60;
            unsigned int seconds = time / 60;
            sprintf(out, "%d:%02d:%02d", seconds / 60, seconds % 60, hundredths);
            DrawRgbText(g_heatFont, value, p_control->m_x + 0xc8, y, color);
            const char* text = Format("%d", entry->m_gain);
            DrawRgbText(g_heatFont, text, p_control->m_x + 0x172, y, color);
            text = Format("$%d,%02d", entry->m_prize / 100, entry->m_prize % 100);
            DrawRgbText(g_heatFont, text, p_control->m_x + 0x1cc, y, color);
        }
    }
}

// FUNCTION: RCRACERS 0x0042c320
int __fastcall OnHeatResults(int p_id, int p_value)
{
    switch (p_id) {
    case -1:
    case 0x76d:
        CloseHeatResults();

        if (g_profile.m_cup.NextTrack()) {
            OpenUpgradeShop();
        } else {
            OpenMenu("heat_results.tbi", OnFinalResults, (MenuSetup) SetupFinalResults, &g_unk0x0046ff80);
        }

        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042c370
void __fastcall CloseHeatResults()
{
    g_heatTitleFont->Release();
    g_heatFont->Release();
}

// the ranking between two tracks
// FUNCTION: RCRACERS 0x0042c390
void __fastcall SetupRanking(TBInterface* p_page)
{
    PlayResultMusic();
    g_rankingPage = p_page->m_unk0x04;
    g_rankingTitleFont = LoadFont("heat_results1.tbf");
    g_rankingFont = LoadFont("heat_results2.tbf");
    SetButtonFrame(0x8a6, g_profile.m_cup.m_mode);
    SetHandlers(0x8a6, DrawRankingTitle, 0, OnRanking);
    SetHandlers(0x8a5, DrawRankingList, 0, OnRanking);
    ShowCupStages();
    SetScrollBarRange(0x8a4, 0, 0xf, 5);

    PlayerEntry* entries[16];
    SortPlayers(entries, ComparePoints);
    int place = FindOwnEntry(entries, g_profile.m_cup.m_count);

    SetScrollBarValue(0x8a4, place - 2);
    SetScrollBarTarget(0x8a4, 0x8a5);
}

// FUNCTION: RCRACERS 0x0042c490
void __fastcall DrawRankingTitle(TBIButton* p_control)
{
    p_control->Draw();

    char title[0x50];
    sprintf(title, "%s %s", GetTrackListName(g_profile.m_cup.m_mode), "RANGLISTE");
    ToUpper(title);
    DrawTitle(g_rankingTitleFont, title, p_control);
}

// FUNCTION: RCRACERS 0x0042c530
void __fastcall DrawRankingList(TBIButton* p_control)
{
    p_control->Draw();

    PALETTEENTRY fill = {0, 0x24, 0, 0};
    TBPaletteSearch* palette = p_control->m_surface->m_palette;
    p_control->m_surface->SetColor(palette->FindNearest(&fill, 10, 0xec));
    p_control->m_surface->SetMode(8);
    p_control->m_surface->DrawRect(p_control);
    p_control->m_surface->AddClip(p_control, 0);

    PlayerEntry* entries[16];
    int count = SortPlayers(entries, ComparePoints);

    int y = p_control->m_y + 2;
    int first = GetScrollBarValue(0x8a4);
    int last = ClampRow(first + 5, count);

    for (int i = first; i < last; y += 0x1c, i++) {
        PlayerEntry* entry = entries[i];
        int color = 0xff00;

        if (entry == &g_profile.m_cup.m_entries[0]) {
            color = 0xffffff;
        }

        char line[0x50];
        sprintf(line, "%d.", i + 1);
        DrawRgbText(g_rankingFont, line, p_control->m_x + 4, y, color);
        DrawRgbText(g_rankingFont, entry->m_name, p_control->m_x + 0x65, y, color);
        sprintf(line, "%d", entry->m_points);
        DrawRgbText(g_rankingFont, line, p_control->m_x + 0xe9, y, color);
    }
}

// the tracks of the cup: which ones are done and which one is next
// FUNCTION: RCRACERS 0x0042c6e0
void __fastcall ShowCupStages()
{
    SetControlFlags(0x400, 0x8a3, 0);

    int i;

    for (i = 0; i < 8; i++) {
        SetControlFlags(0x400, g_stageButtons[i], 0);
    }

    if (g_profile.m_cup.m_trackCount == 4) {
        for (i = 0; i <= 3; i++) {
            SetControlFlags(0xc, g_stageButtons[i], 0);
        }

        for (i = 5; i <= 8; i++) {
            int number = GetTrackNumber(g_profile.m_cup.m_tracks[i - 5].m_name);
            SetButtonFrame(g_stageButtons[i - 1], number * 3 + GetStageState(i - 5) - 3);
        }
    } else {
        for (i = 1; i <= 4; i++) {
            SetButtonFrame(g_stageButtons[i - 1], GetStageState(i - 1));
        }

        for (i = 5; i <= 8; i++) {
            SetButtonFrame(g_stageButtons[i - 1], i * 3 + GetStageState(i - 1) - 3);
        }
    }

    SetButtonFrame(0x8a3, 8 - GetTrackNumber(g_profile.m_cup.m_tracks[g_profile.m_cup.m_current].m_name));
}

// FUNCTION: RCRACERS 0x0042c830
int __fastcall OnRanking(int p_id, int p_value)
{
    switch (p_id) {
    case 0x899:
        g_profile.Save(1);
        CloseRanking();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case -1:
    case 0x89a:
        CloseRanking();
        g_profile.m_cup.SetupTrack();
        g_profile.m_cup.SetupViews();
        g_race.Start();
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042c8b0
void __fastcall CloseRanking()
{
    g_rankingTitleFont->Release();
    g_rankingFont->Release();
}

// FUNCTION: RCRACERS 0x0042c8d0
void __fastcall SetupQualifyingResults(TBInterface* p_page)
{
    PlayResultMusic();
    g_qualifyingPage = p_page->m_unk0x04;
    g_qualifyingTitleFont = LoadFont("heat_results1.tbf");
    g_qualifyingFont = LoadFont("heat_results2.tbf");
    SetHandlers(0x76c, DrawQualifyingHeader, 0, OnQualifyingResults);
    SetButtonFrame(0x76f, g_profile.m_cup.m_mode);
    SetHandlers(0x76f, DrawQualifyingTitle, 0, OnQualifyingResults);
    SetHandlers(0x770, DrawQualifyingList, 0, OnQualifyingResults);
    g_profile.m_cup.SetupTrack();
    SetScrollBarRange(0x771, 0, 0x13, 5);

    PlayerEntry* entries[16];
    SortPlayers(entries, CompareTimes);
    int place = FindOwnEntry(entries, g_profile.m_cup.m_count);

    SetScrollBarValue(0x771, place / 4 * 5);
    SetScrollBarTarget(0x771, 0x770);
}

// FUNCTION: RCRACERS 0x0042c9f0
void __fastcall DrawQualifyingHeader(TBIButton* p_control)
{
    p_control->Draw();
    DrawRgbText(g_qualifyingFont, "NAME", 0x87, 0xa3, 0xff00);

    if (g_prefs.m_raceType == 1) {
        DrawRgbText(g_qualifyingFont, Format("%s-%s", "RUNDEN", "ZEIT"), 0x13d, 0xa3, 0xff00);
    } else {
        DrawRgbText(g_qualifyingFont, "ZEIT", 0x147, 0xa3, 0xff00);
    }

    DrawRgbText(g_qualifyingFont, "PUNKTE", 0x1e7, 0xa3, 0xff00);
}

// FUNCTION: RCRACERS 0x0042ca80
void __fastcall DrawQualifyingTitle(TBIButton* p_control)
{
    p_control->Draw();

    char title[0x50];
    sprintf(title, "%s - %s", g_track.m_info.m_title, "QUALIFIZIERUNGSERGEBNISSE");
    ToUpper(title);
    DrawTitle(g_qualifyingTitleFont, title, p_control);
}

// FUNCTION: RCRACERS 0x0042cb20
void __fastcall DrawQualifyingList(TBIButton* p_control)
{
    p_control->Draw();

    TBPaletteSearch* palette = p_control->m_surface->m_palette;
    PALETTEENTRY fill = {0, 0x24, 0, 0};
    PALETTEENTRY header = {0, 0x30, 0, 0};
    PALETTEENTRY border = {0, 0xff, 0, 0};
    int fillColor = palette->FindNearest(&fill, 10, 0xec);
    int headerColor = palette->FindNearest(&header, 10, 0xec);
    int borderColor = palette->FindNearest(&border, 10, 0xec);

    p_control->m_surface->SetColor(fillColor);
    p_control->m_surface->SetMode(8);
    p_control->m_surface->DrawRect(p_control);
    p_control->m_surface->AddClip(p_control, 0);

    PlayerEntry* entries[16];
    SortPlayers(entries, CompareTimes);

    int y = p_control->m_y + 2;
    int first = GetScrollBarValue(0x771);
    int last = ClampRow(first + 9, 20);

    for (int i = first; i < last; y += 0x1c, i++) {
        int rank = i % 5;

        if (rank == 0) {
            TBRect rect(p_control->m_x, y, p_control->m_width, 0x19);
            p_control->m_surface->SetColor(headerColor);
            p_control->m_surface->SetMode(8);
            p_control->m_surface->DrawRect(&rect);
            p_control->m_surface->SetColor(borderColor);
            g_qualifyingFont->DrawString(p_control->m_surface, g_heatNames[i / 5 & 3], p_control->m_x + 4, y, -1);
        } else {
            PlayerEntry* entry = entries[i / 5 * 4 + rank - 1];
            int color = 0xff00;

            if (entry == &g_profile.m_cup.m_entries[0]) {
                color = 0xffffff;
            }

            char line[0x50];
            sprintf(line, "%d.", rank);
            DrawRgbText(g_qualifyingFont, line, p_control->m_x + 4, y, color);
            DrawRgbText(g_qualifyingFont, entry->m_name, p_control->m_x + 0x1c, y, color);

            char value[0x50];
            char* out = value;

            if (g_prefs.m_raceType == 1) {
                out += sprintf(value, "%d - ", entry->m_laps);
            }

            unsigned int time = entry->m_time;
            unsigned int hundredths = time % 60 * 100 / 60;
            unsigned int seconds = time / 60;
            sprintf(out, "%d:%02d:%02d", seconds / 60, seconds % 60, hundredths);
            DrawRgbText(g_qualifyingFont, value, p_control->m_x + 0xc8, y, color);

            if (entry == entries[0]) {
                sprintf(line, "%d - %s", entry->m_gain, "Beste Zeit");
                DrawRgbText(g_qualifyingFont, line, p_control->m_x + 0x168, y, color);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0042cec0
int __fastcall OnQualifyingResults(int p_id, int p_value)
{
    switch (p_id) {
    case 0x76e:
        g_profile.Save(1);
        CloseQualifyingResults();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    case -1:
    case 0x76d:
        CloseQualifyingResults();
        g_profile.m_cup.SetupTrack();
        g_profile.m_cup.SetupViews();
        g_race.Start();
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042cf30
void __fastcall CloseQualifyingResults()
{
    g_qualifyingTitleFont->Release();
    g_qualifyingFont->Release();
}

// FUNCTION: RCRACERS 0x0042cf50
void __fastcall SetupFinalResults(TBInterface* p_page)
{
    g_finalPage = p_page->m_unk0x04;
    g_finalTitleFont = LoadFont("heat_results1.tbf");
    g_finalFont = LoadFont("heat_results2.tbf");
    SetHandlers(0x76c, DrawFinalHeader, 0, OnFinalResults);
    SetButtonFrame(0x76f, g_profile.m_cup.m_mode);
    SetHandlers(0x76f, DrawFinalTitle, 0, OnFinalResults);
    SetHandlers(0x770, DrawFinalList, 0, OnFinalResults);
    SetScrollBarRange(0x771, 0, 0xf, 4);

    PlayerEntry* entries[16];
    int count = SortPlayers(entries, ComparePoints);
    int place = FindOwnEntry(entries, count);

    g_profile.m_wonCup = g_profile.m_cup.m_mode;
    g_profile.m_wonPlace = place + 1;
    g_profile.Save(1);
    SetScrollBarValue(0x771, place - 4);
    SetScrollBarTarget(0x771, 0x770);
    StopMusicTrack();
    g_finalSound = 0xbbc;
    StartSound(g_finalSound, 0);
}

// FUNCTION: RCRACERS 0x0042d090
void __fastcall DrawFinalTitle(TBIButton* p_control)
{
    p_control->Draw();

    char title[0x50];
    sprintf(title, "%s - %s", GetTrackListName(g_profile.m_cup.m_mode), "ENDERGEBNISSE");
    ToUpper(title);
    DrawTitle(g_finalTitleFont, title, p_control);
}

// FUNCTION: RCRACERS 0x0042d130
void __fastcall DrawFinalHeader(TBIButton* p_control)
{
    p_control->Draw();
    DrawRgbText(g_finalFont, "NAME", 0x93, 0xa3, 0xff00);
    DrawRgbText(g_finalFont, "PUNKTE", 0x12b, 0xa3, 0xff00);
    DrawRgbText(g_finalFont, "PR\xc4MIE", 0x18d, 0xa3, 0xff00);
}

// FUNCTION: RCRACERS 0x0042d1a0
void __fastcall DrawFinalList(TBIButton* p_control)
{
    p_control->Draw();

    TBPaletteSearch* palette = p_control->m_surface->m_palette;
    PALETTEENTRY fill = {0, 0x24, 0, 0};
    PALETTEENTRY header = {0, 0x30, 0, 0};
    PALETTEENTRY border = {0, 0xff, 0, 0};
    int fillColor = palette->FindNearest(&fill, 10, 0xec);
    palette->FindNearest(&header, 10, 0xec);
    palette->FindNearest(&border, 10, 0xec);

    p_control->m_surface->SetColor(fillColor);
    p_control->m_surface->SetMode(8);
    p_control->m_surface->DrawRect(p_control);
    p_control->m_surface->AddClip(p_control, 0);

    PlayerEntry* entries[16];
    SortPlayers(entries, ComparePoints);

    int y = p_control->m_y + 2;
    int first = GetScrollBarValue(0x771);
    int last = ClampRow(first + 9, 16);

    for (int i = first; i < last; y += 0x1c, i++) {
        PlayerEntry* entry = entries[i];
        int color = 0xff00;

        if (entry == &g_profile.m_cup.m_entries[0]) {
            color = 0xffffff;
        }

        char line[0x50];
        sprintf(line, "%d.", i + 1);
        DrawRgbText(g_finalFont, line, p_control->m_x + 4, y, color);
        DrawRgbText(g_finalFont, entry->m_name, p_control->m_x + 0x28, y, color);
        sprintf(line, "%d", entry->m_points);
        DrawRgbText(g_finalFont, line, p_control->m_x + 0xd4, y, color);

        if (i < 3) {
            int prize = g_profile.m_cup.GetPrize(-1 - i);
            sprintf(line, "$%d,%02d", prize / 100, prize % 100);
            DrawRgbText(g_finalFont, line, p_control->m_x + 0x118, y, color);
        }
    }
}

// FUNCTION: RCRACERS 0x0042d420
int __fastcall OnFinalResults(int p_id, int p_value)
{
    switch (p_id) {
    case -2:
        if (g_finalSound && IsSoundIdle(g_finalSound)) {
            PlayResultMusic();
            g_finalSound = 0;
        }

        break;
    case -1:
    case 0x76d:
        CloseFinalResults();

        if (g_profile.m_wonPlace <= 3) {
            OpenMenu("circuit_results.tbi", OnCupReward, (MenuSetup) SetupCupReward, &g_unk0x0046ff80);
        } else {
            g_profile.m_cup.Clear();
            OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        }

        break;
    case 0x76e:
        CloseFinalResults();
        g_profile.m_cup.Clear();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042d4c0
void __fastcall CloseFinalResults()
{
    g_finalTitleFont->Release();
    g_finalFont->Release();
}

// FUNCTION: RCRACERS 0x0042d4e0
void __fastcall SetupCupReward(TBInterface* p_page)
{
    g_rewardPage = p_page->m_unk0x04;
    g_rewardFont = LoadFont("circuit_reward.tbf");
    SetButtonFrame(0x44c, g_profile.m_cup.m_mode);
    SetHandlers(0x44d, DrawCupReward, 0, OnCupReward);
    SetHandlers(0x44e, DrawCupReward, 0, OnCupReward);
    SetHandlers(0x44f, DrawCupReward, 0, OnCupReward);
    StopAllSounds();

    if (g_profile.m_wonPlace <= 3) {
        StopMusicTrack();
        g_rewardSound = 0xbc3;
        StartSound(g_rewardSound, 0);
    } else {
        PlayResultMusic();
        g_rewardSound = 0;
    }

    if (g_profile.m_wonPlace == 1) {
        StartSound(g_cupWinSounds[g_profile.m_cup.m_mode], 0);
    }
}

// the name of one of the first three on the winners rostrum
// FUNCTION: RCRACERS 0x0042d5a0
void __fastcall DrawCupReward(TBIButton* p_control)
{
    p_control->Draw();

    int place;

    switch (p_control->m_id) {
    case 0x44f:
        place = 2;
        break;
    case 0x44e:
        place = 1;
        break;
    case 0x44d:
        place = 0;
        break;
    default:
        return;
    }

    int color = g_rewardColors[place];

    PlayerEntry* entries[16];
    SortPlayers(entries, ComparePoints);

    const char* name = entries[place]->m_name;
    int x = (p_control->m_width - g_rewardFont->GetWidth(name, -1, 1)) / 2 + p_control->m_x;
    int y = (p_control->m_height - g_rewardFont->GetHeight(name, -1)) / 2 + p_control->m_y;

    ScreenBuffer()->SetColor(0xc);
    g_rewardFont->DrawString(ScreenBuffer(), name, x + 1, y + 1, -1);
    ScreenBuffer()->SetColor(color);
    g_rewardFont->DrawString(ScreenBuffer(), name, x, y, -1);
}

// FUNCTION: RCRACERS 0x0042d6b0
int __fastcall OnCupReward(int p_id, int p_value)
{
    switch (p_id) {
    case -2:
        if (g_rewardSound && IsSoundIdle(g_rewardSound)) {
            PlayResultMusic();
            g_rewardSound = 0;
        }

        break;
    case -1:
    case 0x44c:
    case 0x44d:
    case 0x44e:
    case 0x44f:
        CloseCupReward();
        g_profile.m_cup.Clear();
        OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042d730
void __fastcall CloseCupReward()
{
    g_rewardFont->Release();
}
