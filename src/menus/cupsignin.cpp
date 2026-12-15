// the sign-in for a cup: the list of the players who have one under way, the difficulty and the cars
#include "menus/screens.h"
#include "menus/vdraw.h"

#include "chaos/gui/editbutton.h"
#include "shell/myeditbutton.h"
#include "shell/scrollbar.h"
#include "shell/windowlib.h"
#include "sim/players.h"

#include <stdio.h>
#include <string.h>

char* __fastcall ToUpper(char* p_string);      // 0x404990
char* __fastcall GetTrackListName(int p_list); // 0x428800
char* __cdecl Format(const char* p_format, ...);

// playerfile.cpp
bool __fastcall DeletePlayer(const char* p_name);     // 0x42e260
bool __fastcall FindFirstPlayer(Profile* p_profile); // 0x42e3a0
bool __fastcall FindNextPlayer(Profile* p_profile);  // 0x42e4c0

void __fastcall SetEditText(int p_id, char* p_text, int p_maxLength); // 0x407a30
void __fastcall SetEditColors(int p_id, int p_textColor, int p_backColor, int p_selTextColor, int p_selBackColor,
                              int p_cursorColor);                     // 0x407a80
int __fastcall SetEditFlags(int p_id, int p_flags);                   // 0x407af0
void __fastcall SetEditMargins(int p_id, int p_marginX, int p_marginY); // 0x407b30
int __fastcall ClickControl(int p_id, int p_input);                   // 0x433240, as if it was clicked

typedef int(__fastcall* CompareEntries)(PlayerEntry* p_a, PlayerEntry* p_b);
void __fastcall SortEntries(PlayerEntry** p_entries, int p_count, CompareEntries p_compare); // 0x427c70

extern const int g_difficultyChoices[2]; // 0x463414

#include "menus/signin.h"
#include "chaos/input/mouse.h"

void __fastcall SetupDeleteDialog();
int __fastcall OnDeleteBar(TBIButton* p_button, int p_event);
int __fastcall OnDeleteDialog(int p_id, int p_value);
void __fastcall SetupSignIn(TBInterface* p_page);
void __fastcall OnDrawSignInTitle(TBIButton* p_button);
void __fastcall OnDrawPlayerList(TBIButton* p_button);
int __fastcall OnPlayerListClick(TBIButton* p_button, int p_event);
void __fastcall UpdatePlayerScroll();
int __fastcall OnDifficulty(TBIButton* p_button, int p_event);
void __fastcall OnDrawPlayerStats(TBIButton* p_button);
int __fastcall OnSignInDialog(int p_id, int p_value);
void __fastcall ReleaseSignIn();
int __fastcall CompareNames(const char* p_a, const char* p_b);
bool __fastcall AskDeletePlayer();

// the order in which the cars are shown
// GLOBAL: RCRACERS 0x00463420
extern const int g_signInCars[4] = {2, 1, 3, 0};

// GLOBAL: RCRACERS 0x00468dfc
const char* g_placeSuffixes[4] = {".", ".", ".", "."};

// GLOBAL: RCRACERS 0x0046a9b4
const char* g_upgradeNames[3] = {"Reifen", "Sto\xdf" "d\xe4mpfer", "Motor"};

// the difficulty chosen on the screen
// GLOBAL: RCRACERS 0x010d90ec
int g_signInDifficulty;

// GLOBAL: RCRACERS 0x010d90f0
int g_signInPage;

// in the sorted list, -1 = the name is a new one
// GLOBAL: RCRACERS 0x010d90f4
int g_selectedPlayer;

// the text of the edit field
// GLOBAL: RCRACERS 0x010d90f8
char g_selectedName[12];

// GLOBAL: RCRACERS 0x010d9104
int g_deleteChoice;

// the name g_selectedPlayer belongs to
// GLOBAL: RCRACERS 0x010d9108
char g_listedName[12];

// GLOBAL: RCRACERS 0x010d9114
TBFont* g_signInTitleFont;

// GLOBAL: RCRACERS 0x010d9118
TBFont* g_signInListFont;

// GLOBAL: RCRACERS 0x010d911c
TBFont* g_signInStatFont;

// only players with a cup under way or finished are listed
inline int CollectPlayers(Profile& p_profile, char p_names[][11])
{
    int count = 0;

    if (FindFirstPlayer(&p_profile)) {
        if (p_profile.m_cup.m_active || p_profile.m_wonPlace) {
            memcpy(p_names[count++], p_profile.m_name, 11);
        }

        while (FindNextPlayer(&p_profile)) {
            if (p_profile.m_cup.m_active || p_profile.m_wonPlace) {
                memcpy(p_names[count++], p_profile.m_name, 11);
            }
        }
    }

    return count;
}

inline int Limit(int p_value, int p_min, int p_max)
{
    return p_value < p_max ? (p_value > p_min ? p_value : p_min) : p_max;
}

// FUNCTION: RCRACERS 0x00428f80
void __fastcall SetupDeleteDialog()
{
    g_deleteChoice = 0;
    SetHandlers(0xc1f, 0, OnDeleteBar, OnDeleteDialog);
    SetControlFlags(0x201, 0xc1f, 0);
}

// the bar that runs out, a button closes the dialog
// FUNCTION: RCRACERS 0x00428fc0
int __fastcall OnDeleteBar(TBIButton* p_button, int p_event)
{
    if (g_deleteChoice) {
        CloseDialog();
        return p_event;
    }

    if (p_button->m_frame < p_button->m_firstFrame + p_button->m_frameCount - 1) {
        p_button->m_frame++;
        p_button->m_redraw++;
        RedrawControls(1, 0xc1c, 0);
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x00429010
int __fastcall OnDeleteDialog(int p_id, int p_value)
{
    switch (p_id) {
    case 0xc1e:
        g_deleteChoice = 1;
        break;
    case 0xc1d:
        g_deleteChoice = 2;
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x00429040
bool __fastcall AskDeletePlayer()
{
    OpenDialog("delete_player.tbi", OnDeleteDialog, SetupDeleteDialog, &g_unk0x0046ff80);
    return g_deleteChoice == 1;
}

// as an inline accessor the palette is loaded after the colour has been stored
static inline TBPaletteSearch* ScreenPalette()
{
    return ((TBBuffer*) g_winBuffer)->m_palette;
}

// the palette entry closest to p_rgb
// FUNCTION: RCRACERS 0x00429070
int __fastcall GetColorIndex(unsigned int p_rgb)
{
    PALETTEENTRY color = {GetRValue(p_rgb), GetGValue(p_rgb), (unsigned char) ((int) p_rgb >> 16), 0};

    return ScreenPalette()->FindNearest(&color, 10, 0xec);
}

// FUNCTION: RCRACERS 0x004290b0
void __fastcall SetupSignIn(TBInterface* p_page)
{
    PlayResultMusic();
    g_signInPage = p_page->m_unk0x04;
    g_selectedPlayer = -1;
    g_profile.Load(1);
    g_signInDifficulty = g_profile.m_difficulty;
    memcpy(g_selectedName, g_profile.m_name, 11);
    memset(g_listedName, 0, 11);

    int textColor = GetColorIndex(0);
    int backColor = GetColorIndex(0xd8f090);
    int cursorColor = GetColorIndex(0xe0e0e8);

    SetEditText(0x2716, g_selectedName, 11);
    SetEditColors(0x2716, textColor, -1, backColor, textColor, cursorColor);
    SetEditMargins(0x2716, 0x13, 0xd);
    SetEditFlags(0x2716, 1);

    MyEditButton* edit = (MyEditButton*) FindButton(0x2716, 0);

    if (edit) {
        edit->SetFont(1, "edit.tbf");
    }

    g_signInTitleFont = LoadFont("heat_results1.tbf");
    g_signInListFont = LoadFont("circuit_signin.tbf");
    g_signInStatFont = LoadFont("chat.tbf");

    SetHandlers(0x2718, OnDrawPlayerStats, 0, OnSignInDialog);
    g_vehicleDisplay.Open("c_signin.rbx");
    SetHandlers(0x2717, OnDrawSignInTitle, 0, OnSignInDialog);
    SetHandlers(0x2715, OnDrawPlayerList, OnPlayerListClick, OnSignInDialog);
    SetHandlers(0x2719, 0, OnDifficulty, OnSignInDialog);
    SetHandlers(0x271a, 0, OnDifficulty, OnSignInDialog);

    TBIButton* button = FindButton(0x2719, 0);

    if (button) {
        OnDifficulty(button, 0);
    }

    button = FindButton(0x271a, 0);

    if (button) {
        OnDifficulty(button, 0);
    }

    UpdatePlayerScroll();
    SetScrollBarTarget(0x2714, 0x2715);
}

// FUNCTION: RCRACERS 0x004292b0
void __fastcall OnDrawSignInTitle(TBIButton* p_button)
{
    p_button->Draw();

    char text[0x50];
    sprintf(text, "F\xdcR RENNSTRECKE ANMELDEN");
    ToUpper(text);

    int x = (p_button->m_width - g_signInTitleFont->GetWidth(text, -1, 1)) / 2 + p_button->m_x;
    int y = (p_button->m_height - g_signInTitleFont->GetHeight(text, -1)) / 2 + p_button->m_y;

    DrawRgbText(g_signInTitleFont, text, x, y, 0xffffff);
}

// FUNCTION: RCRACERS 0x00429340
void __fastcall OnDrawPlayerList(TBIButton* p_button)
{
    p_button->Draw();

    int backColor = GetColorIndex(0x2400);
    int selectedColor = GetColorIndex(0x3000);
    GetColorIndex(0xff00);

    p_button->m_surface->SetColor(backColor);
    p_button->m_surface->SetMode(8);
    p_button->m_surface->DrawRect(p_button);
    p_button->m_surface->AddClip(p_button, 0);

    Profile profile;
    char names[100][11];
    char* entries[100];
    int count = CollectPlayers(profile, names);

    for (int n = 0; n < count; n++) {
        entries[n] = names[n];
    }

    SortEntries((PlayerEntry**) entries, count, (CompareEntries) CompareNames);

    if (strcmp(g_selectedName, g_listedName)) {
        memcpy(g_listedName, g_selectedName, 11);
        g_selectedPlayer = -1;

        for (int i = 0; i < count; i++) {
            if (_stricmp(g_selectedName, entries[i]) == 0) {
                g_selectedPlayer = i;

                if (profile.Read(entries[i])) {
                    g_signInDifficulty = profile.m_difficulty;
                    ClickControl(0x2719, 0);
                    ClickControl(0x271a, 0);
                    RedrawControls(1, 0x2719, 0);
                    RedrawControls(1, 0x271a, 0);
                }

                break;
            }
        }
    }

    int y = p_button->m_y + 7;
    int first = GetScrollBarValue(0x2714);
    int last = Limit(first + 3, 0, count);

    for (int row = first; row < last; y += 0x1c, row++) {
        if (profile.Read(entries[row])) {
            if (row == g_selectedPlayer) {
                TBRect rect(p_button->m_x, y, p_button->m_width, 0x19);
                p_button->m_surface->SetColor(selectedColor);
                p_button->m_surface->SetMode(8);
                p_button->m_surface->DrawRect(&rect);
            }

            DrawRgbText(g_signInListFont, profile.m_name, 0x5a, y, 0xff00);

            if (profile.m_cup.m_active) {
                const char* list = GetTrackListName(profile.m_cup.m_mode);
                DrawRgbText(g_signInListFont, list, 0xd5, y, 0xff00);
                DrawRgbText(g_signInListFont, "L\xe4uft", 0x1c2, y, 0xff00);
            } else if (profile.m_wonPlace) {
                const char* list = GetTrackListName(profile.m_wonCup);
                DrawRgbText(g_signInListFont, list, 0xd5, y, 0xff00);
                const char* place = Format("Beendet %d%s", profile.m_wonPlace,
                                           g_placeSuffixes[profile.m_wonPlace - 1 > 3 ? 3 : profile.m_wonPlace - 1]);
                DrawRgbText(g_signInListFont, place, 0x1c2, y, 0xff00);
            }

            const char* credits = Format("$%d,%02d", profile.m_credits / 100, profile.m_credits % 100);
            DrawRgbText(g_signInListFont, credits, 0x264, y, 0xff00);
        }
    }

    p_button->m_redraw = 1;
}

// FUNCTION: RCRACERS 0x004297e0
int __fastcall CompareNames(const char* p_a, const char* p_b)
{
    return _stricmp(p_a, p_b);
}

// FUNCTION: RCRACERS 0x004297f0
int __fastcall OnPlayerListClick(TBIButton* p_button, int p_event)
{
    if ((p_event & 1) && (g_unk0x010dbf50 & 6)) {
        Profile profile;
        char names[100][11];
        char* entries[100];
        int count = CollectPlayers(profile, names);

        for (int n = 0; n < count; n++) {
            entries[n] = names[n];
        }

        SortEntries((PlayerEntry**) entries, count, (CompareEntries) CompareNames);

        int first = GetScrollBarValue(0x2714);
        int row = (g_mouseY - p_button->m_y - 7) / 28 + first;
        g_selectedPlayer = row >= count - 1 ? count - 1 : max(row, 0);

        if (g_selectedPlayer != -1) {
            memcpy(g_selectedName, entries[g_selectedPlayer], 11);
            SetEditText(0x2716, g_selectedName, 11);
        }
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x004299b0
void __fastcall UpdatePlayerScroll()
{
    Profile profile;
    int count = 0;

    if (FindFirstPlayer(&profile)) {
        if (profile.m_cup.m_active || profile.m_wonPlace) {
            count++;
        }

        while (FindNextPlayer(&profile)) {
            if (profile.m_cup.m_active || profile.m_wonPlace) {
                count++;
            }
        }
    }

    SetScrollBarRange(0x2714, 0, count - 1, 1);
    int value = GetScrollBarValue(0x2714);
    if (value >= count - 1) {
        value = count - 1;
    } else if (value <= 0) {
        value = 0;
    }
    SetScrollBarValue(0x2714, value);
}

// FUNCTION: RCRACERS 0x00429a60
int __fastcall OnDifficulty(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_difficultyChoices, &g_signInDifficulty);
}

// the cars of the cup under way, with their upgrades
// FUNCTION: RCRACERS 0x00429a70
void __fastcall OnDrawPlayerStats(TBIButton* p_button)
{
    p_button->Draw();
    p_button->m_redraw++;

    Profile profile;

    if (profile.Read(g_selectedName) && (profile.m_cup.m_active || profile.m_wonPlace)) {
        g_vehicleDisplay.Begin();

        int x = p_button->m_x;

        for (int n = 0; n < 4; n++) {
            int car = g_signInCars[n];
            x += p_button->m_width / 5;

            if (profile.m_cup.m_active && profile.m_cup.m_entries[0].m_car == car + 1) {
                Rect frame;
                frame.x = x - 0x30;
                frame.y = 0xbc;
                frame.right = frame.x + 0x5e;
                frame.bottom = 0x103;
                g_screen.DrawFrame(&frame, g_fixedColorIndex[0]);
                frame.x++;
                frame.y--;
                frame.right++;
                frame.bottom--;
                g_screen.DrawFrame(&frame, g_fixedColorIndex[16]);
            }

            g_vehicleDisplay.Load(car, car, profile.m_colors[car], 0);
            g_vehicleDisplay.Draw(car, x, 0xe8);

            int y = 0x106;

            for (int part = 2; part >= 0; part--) {
                ((TBBuffer*) g_winBuffer)->SetColor(g_fixedColorIndex[0]);
                g_signInStatFont->DrawString((TBBuffer*) g_winBuffer, g_upgradeNames[part],
                                             x - g_signInStatFont->GetWidth(g_upgradeNames[part], -1, 1) - 10, y, -1);

                for (int level = 0; level < 4; level++) {
                    Rect box;
                    box.x = x - 4 + level * 13;
                    box.y = y + 3;
                    box.right = box.x + 10;
                    box.bottom = box.y + 10;
                    g_screen.DrawFrame(&box, g_fixedColorIndex[8]);
                    box.x++;
                    box.y--;
                    box.right++;
                    box.bottom--;

                    if (level < profile.m_levels[car][part]) {
                        g_screen.FillRect(&box, g_fixedColorIndex[4]);
                    }
                }

                y += g_signInStatFont->GetHeight(g_upgradeNames[part], -1) + 1;
            }
        }

        g_vehicleDisplay.End();
    }
}

// FUNCTION: RCRACERS 0x00429d00
int __fastcall OnSignInDialog(int p_id, int p_value)
{
    switch (p_id) {
    case 0x2713:
        ReleaseSignIn();
        g_unk0x010dac60.GoBack(0);
        break;
    case 0x2712:
        g_profile.Read(g_selectedName);
        g_profile.m_difficulty = g_signInDifficulty;

        if (g_profile.Register(1)) {
            g_profile.Save(1);
            g_unk0x010dac60.GoOn(0);
            ReleaseSignIn();
        }

        break;
    case 0x2711:
    {
        Profile profile;

        if (profile.Read(g_selectedName) && (profile.m_cup.m_active || profile.m_wonPlace) && AskDeletePlayer()) {
            DeletePlayer(g_selectedName);
            UpdatePlayerScroll();
            g_selectedPlayer = -1;
        }

        break;
    }
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x00429de0
void __fastcall ReleaseSignIn()
{
    g_signInTitleFont->Release();
    g_signInListFont->Release();
    g_signInStatFont->Release();
    g_vehicleDisplay.Close();
}

// FUNCTION: RCRACERS 0x00429e10
void __fastcall OpenCircuitSignIn()
{
    OpenMenu("circ_signin.tbi", OnSignInDialog, (MenuSetup) SetupSignIn, &g_unk0x0046ff80);
}

// the settings of the next screen
// FUNCTION: RCRACERS 0x00429e30
void __fastcall Unk0x00429e30()
{
    RedrawControls(1, 0x4c1, 0);
    RedrawControls(1, 0x4c4, 0);
    RedrawControls(1, 0x4c2, 0);
    RedrawControls(1, 0x4c3, 0);
    RedrawControls(1, 0x4c5, 0);
}
