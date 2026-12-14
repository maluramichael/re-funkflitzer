// the screen to choose one track
#include "menus/screens.h"
#include "menus/signin.h"

#include "sim/script.h"
#include "sim/track.h"

#include <stdio.h>
#include <string.h>

extern TrackList g_allTracks; // 0x10dace0

char* __fastcall ToUpper(char* p_string); // 0x404990

void __fastcall SelectTrackButton(int p_button);
int __fastcall OnTrackButton(TBIButton* p_button, int p_event);
void __fastcall DrawTrackInfo(TBIButton* p_control);
int __fastcall OnTrackSelect(int p_id, int p_value);
void __fastcall CloseTrackSelect();
void __fastcall StartChosenTrack();

// the buttons of the tracks of the cups, in their order
// GLOBAL: RCRACERS 0x004635d4
extern const int g_trackButtons[8] = {0x9c5, 0x9c6, 0x9c8, 0x9c7, 0x9ca, 0x9c9, 0x9cb, 0x9cc};

// used by the screen behind this one; the loop over g_trackButtons ends on its address
// GLOBAL: RCRACERS 0x004635f4
extern const int g_unk0x004635f4[4] = {0xef8, 0xef9, 0xed9, 0};

// GLOBAL: RCRACERS 0x0046b578
int g_trackButton = 0x9c5;

// GLOBAL: RCRACERS 0x0046b57c
int g_chosenTrack = -1;

// GLOBAL: RCRACERS 0x0046b580
const char* g_difficultyNames[4] = {
    "Einfach", "Mittel", "Schwer", "H\xf6llisch"};

// GLOBAL: RCRACERS 0x010dac74
void* g_trackSelectMenu;

// GLOBAL: RCRACERS 0x010dac78
TBFont* g_trackSelectFont;

// FUNCTION: RCRACERS 0x00430860
void __fastcall SetupTrackSelect(TBInterface* p_page)
{
    g_trackSelectMenu = (void*) p_page->m_unk0x04;
    g_trackSelectFont = LoadFont("edit.tbf");
    SetHandlers(0x9c5, 0, OnTrackButton, OnTrackSelect);
    SetHandlers(0x9c6, 0, OnTrackButton, OnTrackSelect);
    SetHandlers(0x9c7, 0, OnTrackButton, OnTrackSelect);
    SetHandlers(0x9c8, 0, OnTrackButton, OnTrackSelect);
    SetHandlers(0x9c9, 0, OnTrackButton, OnTrackSelect);
    SetHandlers(0x9ca, 0, OnTrackButton, OnTrackSelect);
    SetHandlers(0x9cb, 0, OnTrackButton, OnTrackSelect);
    SetHandlers(0x9cc, 0, OnTrackButton, OnTrackSelect);
    SetControlFlags(0x400, 0x9d0, 0);
    SetHandlers(0x9cf, DrawTrackInfo, 0, OnTrackSelect);
    SelectTrackButton(g_trackButton);
}

// FUNCTION: RCRACERS 0x00430960
void __fastcall SelectTrackButton(int p_button)
{
    g_trackButton = p_button;

    if (p_button == 0x9d0) {
        g_chosenTrack = g_allTracks.Find("desert");
    } else {
        const char* name = 0;

        for (int cup = 1; cup < 9; cup++) {
            if (g_trackButtons[cup - 1] == p_button) {
                name = GetCupName(cup);
                break;
            }
        }

        g_chosenTrack = g_allTracks.Find(name);
    }

    UpdateMenu(g_trackSelectMenu);
}

// shows the second picture while the mouse is over it, the last one of the chosen track
// FUNCTION: RCRACERS 0x004309e0
int __fastcall OnTrackButton(TBIButton* p_button, int p_event)
{
    if ((p_event & 1) && (g_unk0x010dbf50 & 6)) {
        p_event |= 0x300;
    }

    int previous = p_button->m_frame;
    unsigned int count = p_button->m_frameCount;

    if (count > 0) {
        if (p_button->m_id == g_trackButton) {
            p_button->m_frame = p_button->m_firstFrame + count - 1;
        } else if (p_event & 1) {
            p_button->m_frame = p_button->m_firstFrame + (count > 1);
        } else {
            p_button->m_frame = p_button->m_firstFrame;
        }
    }

    if (previous != p_button->m_frame) {
        p_button->m_redraw = 1;
    }

    return p_event;
}

// left edge of a text centred inside the track info box, which starts at p_x
inline int CenterX(TBIButton* p_control, const char* p_text, int p_x)
{
    return (p_control->m_width - g_trackSelectFont->GetWidth(p_text, -1, 1) - 0x38) / 2 + p_x;
}

// title, difficulty and description of the chosen track, the last one broken into lines
// FUNCTION: RCRACERS 0x00430a50
void __fastcall DrawTrackInfo(TBIButton* p_control)
{
    int x;
    p_control->Draw();

    if (g_chosenTrack == -1) {
        return;
    }

    ScriptInfo* info = g_allTracks.Get(g_chosenTrack);
    x = p_control->m_x + 0x1c;
    int y = p_control->m_y + 0x12;
    char text[256];

    if (_stricmp("Gartenkurs", info->m_title) == 0) {
        sprintf(text, "= %s =", info->m_title);
    } else {
        sprintf(text, "= %s %s =", info->m_title, "Strecke");
    }

    ToUpper(text);
    DrawRgbText(g_trackSelectFont, text, CenterX(p_control, text, x), y, 0xff00);
    y += g_trackSelectFont->GetHeight(text, -1);

    sprintf(text, "%s: %s", "Schwierigkeitsgrad", g_difficultyNames[info->m_unk0xf4]);
    DrawRgbText(g_trackSelectFont, text, CenterX(p_control, text, x), y, 0xff00);
    y += g_trackSelectFont->GetHeight(text, -1);

    strcpy(text, info->m_description);
    char* line = text;

    while (*line) {
        while (*line == ' ') {
            line++;
        }

        if (!*line) {
            break;
        }

        char* next = line + 1;
        char* end = line + strlen(line);
        while (1) {
            int c = *next;

            if (!c) {
                end = next;
                break;
            }

            *next = 0;
            int width = g_trackSelectFont->GetWidth(line, -1, 1);
            *next = c;

            if (width > p_control->m_width - 0x38) {
                break;
            }

            if (c == ' ') {
                end = next;
            }

            next++;
        }

        int rest = *end;
        *end = 0;
        DrawRgbText(g_trackSelectFont, line, CenterX(p_control, line, x), y, 0xff00);
        y += g_trackSelectFont->GetHeight(line, -1);

        if (!rest) {
            break;
        }

        line = end + 1;
    }
}

// FUNCTION: RCRACERS 0x00430cc0
int __fastcall OnTrackSelect(int p_id, int p_value)
{
    switch (p_id) {
    case -1:
    case 0x9cd:
        CloseTrackSelect();
        g_unk0x010dac60.GoBack(1);
        break;
    case 0x9c5:
    case 0x9c6:
    case 0x9c7:
    case 0x9c8:
    case 0x9c9:
    case 0x9ca:
    case 0x9cb:
    case 0x9cc:
    case 0x9d0:
        SelectTrackButton(p_id);

        // a double click starts the race
        if ((p_value & 1) && (g_unk0x010dbf50 & 4)) {
            StartChosenTrack();
        }

        break;
    case 0x9ce:
        StartChosenTrack();
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x00430d30
void __fastcall CloseTrackSelect()
{
    g_trackSelectFont->Release();
}

// FUNCTION: RCRACERS 0x00430d40
void __fastcall StartChosenTrack()
{
    if (g_chosenTrack != -1 && g_allTracks.Has(g_chosenTrack)) {
        g_track.SetInfo(g_allTracks.Get(g_chosenTrack));
        CloseTrackSelect();
        g_unk0x010dac60.GoOn(1);
    }
}
