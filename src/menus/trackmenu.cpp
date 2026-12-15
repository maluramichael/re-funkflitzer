// the screens to choose a cup
#include "menus/tracklist.h"
#include "menus/widgets.h"
#include "sim/players.h"
#include "sim/track.h"
#include "shell/windowlib.h"

#include <stdio.h>
#include <string.h>

char* __fastcall ToUpper(char* p_string);       // 0x404990
char* __fastcall GetTrackListName(int p_list);  // 0x428800
char* __fastcall GetTrackListText(int p_list);  // 0x428810

#include "menus/signin.h"

// the buttons of the eight cups
// GLOBAL: RCRACERS 0x004633f4
extern const int g_cupButtons[8] = {0x6ab, 0x6ac, 0x6ad, 0x6ae, 0x6af, 0x6b0, 0x6b1, 0x6b2};

// used by the sign-in behind this screen; the loop over g_cupButtons ends on its address
// GLOBAL: RCRACERS 0x00463414
extern const int g_difficultyChoices[2] = {10009, 10010};

// the button of the chosen kind of tracks, 0x6a7 to 0x6aa
// GLOBAL: RCRACERS 0x0046a970
int g_trackKind = 0x6a7;

// the font of the text that describes the chosen kind
// GLOBAL: RCRACERS 0x010d90dc
TBFont* g_cupFont;

// GLOBAL: RCRACERS 0x010d90e0
int g_dialogChoice;

// GLOBAL: RCRACERS 0x010d90e4
void* g_trackMenu;

// the button of a kind of tracks under the pointer
// GLOBAL: RCRACERS 0x010d90e8
int g_hoveredKind;

int __fastcall IsCupDone(const char* p_cup, int p_kind);
void __fastcall SelectTrackKind(int p_kind);
void __fastcall StartCup();
void __fastcall OnDrawCupButton(TBIButton* p_button);
int __fastcall OnContinueBar(TBIButton* p_button, int p_event);
int __fastcall OnTrackKindButton(TBIButton* p_button, int p_event);
void __fastcall OnDrawTrackKind(TBIButton* p_button);
int __fastcall OnTrackKindDialog(int p_id, int p_value);

// FUNCTION: RCRACERS 0x00428820
void __fastcall SetupContinueDialog()
{
    g_dialogChoice = 0;
    SetHandlers(0x1fa7, 0, OnContinueBar, OnContinueDialog);
    SetControlFlags(0x201, 0x1fa7, 0);
}

// the bar that runs out, a button closes the dialog
// FUNCTION: RCRACERS 0x00428860
int __fastcall OnContinueBar(TBIButton* p_button, int p_event)
{
    if (g_dialogChoice) {
        CloseDialog();
        return p_event;
    }

    if (p_button->m_frame < p_button->m_firstFrame + p_button->m_frameCount - 1) {
        p_button->m_frame++;
        p_button->m_redraw++;
        RedrawControls(1, 0x1fa4, 0);
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x004288b0
int __fastcall OnContinueDialog(int p_id, int p_value)
{
    switch (p_id) {
    case 0x1fa6:
        g_dialogChoice = 2;
        break;
    case 0x1fa5:
        g_dialogChoice = 1;
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x004288e0
bool AskContinueCup()
{
    OpenDialog("cont_circuit.tbi", OnContinueDialog, SetupContinueDialog, &g_unk0x0046ff80);
    return g_dialogChoice == 1;
}

// FUNCTION: RCRACERS 0x00428910
void __fastcall SetupCupScreen(TBInterface* p_page)
{
    g_trackMenu = (void*) p_page->m_unk0x04;
    g_hoveredKind = 0;
    g_randomTracks.Shuffle();
    g_cupFont = LoadFont("edit.tbf");

    SetHandlers(0x6a7, 0, OnTrackKindButton, OnTrackKindDialog);
    SetHandlers(0x6a8, 0, OnTrackKindButton, OnTrackKindDialog);
    SetHandlers(0x6a9, 0, OnTrackKindButton, OnTrackKindDialog);
    SetHandlers(0x6aa, 0, OnTrackKindButton, OnTrackKindDialog);

    SetControlFlags(0x400, 0x6ab, 0);
    SetControlFlags(0x400, 0x6ac, 0);
    SetControlFlags(0x400, 0x6ad, 0);
    SetControlFlags(0x400, 0x6ae, 0);
    SetControlFlags(0x400, 0x6af, 0);
    SetControlFlags(0x400, 0x6b0, 0);
    SetControlFlags(0x400, 0x6b1, 0);
    SetControlFlags(0x400, 0x6b2, 0);

    SetHandlers(0x6ab, OnDrawCupButton, 0, OnTrackKindDialog);
    SetHandlers(0x6ac, OnDrawCupButton, 0, OnTrackKindDialog);
    SetHandlers(0x6ad, OnDrawCupButton, 0, OnTrackKindDialog);
    SetHandlers(0x6ae, OnDrawCupButton, 0, OnTrackKindDialog);
    SetHandlers(0x6af, OnDrawCupButton, 0, OnTrackKindDialog);
    SetHandlers(0x6b0, OnDrawCupButton, 0, OnTrackKindDialog);
    SetHandlers(0x6b1, OnDrawCupButton, 0, OnTrackKindDialog);
    SetHandlers(0x6b2, OnDrawCupButton, 0, OnTrackKindDialog);
    SetHandlers(0x6b3, OnDrawTrackKind, 0, OnTrackKindDialog);

    SelectTrackKind(g_trackKind);
}

// FUNCTION: RCRACERS 0x00428af0
void __fastcall OnDrawCupButton(TBIButton* p_button)
{
    for (int cup = 1; cup < 9; cup++) {
        if (g_cupButtons[cup - 1] == p_button->m_id) {
            const char* name = GetCupName(cup);

            if (name) {
                int done = 0;

                if ((unsigned char) IsCupDone(name, g_trackKind)) {
                    done = 2;
                }

                p_button->m_frame = p_button->m_firstFrame + done;
            }

            break;
        }
    }

    p_button->Draw();
}

// FUNCTION: RCRACERS 0x00428b50
int __fastcall IsCupDone(const char* p_cup, int p_kind)
{
    TrackList* list = 0;

    switch (p_kind) {
    case 0x6a7:
        list = &g_amateurTracks;
        break;
    case 0x6a8:
        list = &g_proTracks;
        break;
    case 0x6a9:
        list = &g_superTracks;
        break;
    case 0x6aa:
        list = &g_randomTracks;
        break;
    }

    if (p_cup && list && list->Find(p_cup) != -1) {
        return 1;
    }

    return 0;
}

// the buttons of the four kinds: pressed while chosen, lit under the pointer
// FUNCTION: RCRACERS 0x00428bb0
int __fastcall OnTrackKindButton(TBIButton* p_button, int p_event)
{
    if ((p_event & 1) && (g_unk0x010dbf50 & 6)) {
        p_event |= 0x300;
    }

    unsigned int frame = p_button->m_frame;

    if (p_button->m_id == g_trackKind) {
        if (!(p_event & 0x200)) {
            p_button->m_frame = p_button->m_firstFrame + 3;
        } else if (frame < p_button->m_firstFrame + 3) {
            p_button->m_frame = frame + 1;
        }
    } else {
        if (p_event & 1) {
            p_button->m_frame = p_button->m_firstFrame + 1;
        } else {
            p_button->m_frame = p_button->m_firstFrame;
        }
    }

    if (p_button->m_frame != frame) {
        p_button->m_redraw = 1;
    }

    if (p_event & 1) {
        if (g_hoveredKind != p_button->m_id) {
            g_hoveredKind = p_button->m_id;
            UpdateMenu(g_trackMenu);
        }
    } else if (g_hoveredKind == p_button->m_id) {
        g_hoveredKind = 0;
        UpdateMenu(g_trackMenu);
    }

    return p_event;
}

// the name and the description of the chosen kind, wrapped to the width of the button
// FUNCTION: RCRACERS 0x00428c50
void __fastcall OnDrawTrackKind(TBIButton* p_button)
{
    p_button->Draw();

    int list = 0;

    switch (g_trackKind) {
    case 0x6a7:
        list = 0;
        break;
    case 0x6a8:
        list = 1;
        break;
    case 0x6a9:
        list = 2;
        break;
    case 0x6aa:
        list = 3;
        break;
    }

    const char* name = GetTrackListName(list);
    const char* text = GetTrackListText(list);
    int left = p_button->m_x + 0x17;
    int top = p_button->m_y + 0x12;
    char line[0x100];

    sprintf(line, "= %s =", name);
    ToUpper(line);

    int width = g_cupFont->GetWidth(line, -1, 1);
    DrawRgbText(g_cupFont, line, (p_button->m_width - width - 0x2e) / 2 + left, top, 0x3be125);
    TBFont* font = g_cupFont;
    top += font->GetHeight(line, -1);

    sprintf(line, "   %s", text);

    for (char* start = line; *start; start++) {
        while (*start == ' ') {
            start++;
        }

        if (!*start) {
            break;
        }

        char* end = start + 1;
        char* space = start + strlen(start);
        int c;
        while (1) {
            c = *end;

            if (c) {
                *end = 0;
                int length = g_cupFont->GetWidth(start, -1, 1);
                *end = c;

                if (length > p_button->m_width - 0x2e) {
                    break;
                }

                if (c == ' ') {
                    space = end;
                }

                end++;
                continue;
            }

            space = end;
            break;
        }

        int rest = *space;
        *space = 0;

        int x = (p_button->m_width - g_cupFont->GetWidth(start, -1, 1) - 0x2e) / 2 + left;
        DrawRgbText(g_cupFont, start, x, top, 0x3be125);
        top += g_cupFont->GetHeight(start, -1);

        if (!rest) {
            break;
        }

        start = space;
    }
}

// FUNCTION: RCRACERS 0x00428e40
void __fastcall SelectTrackKind(int p_kind)
{
    g_trackKind = p_kind;

    if (p_kind == 0x6aa) {
        g_randomTracks.Shuffle();
    }

    UpdateMenu(g_trackMenu);
}

// FUNCTION: RCRACERS 0x00428e70
int __fastcall OnTrackKindDialog(int p_id, int p_value)
{
    switch (p_id) {
    case -1:
    case 0x6a5:
        g_cupFont->Release();
        g_profile.m_cup.Clear();
        g_unk0x010dac60.GoBack(2);
        break;
    case 0x6a6:
        StartCup();
        break;
    case 0x6a7:
    case 0x6a8:
    case 0x6a9:
    case 0x6aa:
        SelectTrackKind(p_id);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x00428ed0
void __fastcall StartCup()
{
    int mode = 0;
    TrackList* list = 0;

    switch (g_trackKind) {
    case 0x6a7:
        mode = 0;
        list = &g_amateurTracks;
        break;
    case 0x6a8:
        mode = 1;
        list = &g_proTracks;
        break;
    case 0x6a9:
        mode = 2;
        list = &g_superTracks;
        break;
    case 0x6aa:
        mode = 3;
        list = &g_randomTracks;
        break;
    }

    if (g_profile.m_cup.Begin(mode, list)) {
        g_cupFont->Release();
        g_unk0x010dac60.GoOn(2);
    }
}

// FUNCTION: RCRACERS 0x00428f50
void __fastcall ShowCupScreen()
{
    g_profile.Load(1);
    g_profile.m_cup.Clear();
    OpenMenu("circuit_sel.tbi", OnTrackKindDialog, (MenuSetup) SetupCupScreen, &g_unk0x0046ff80);
}
