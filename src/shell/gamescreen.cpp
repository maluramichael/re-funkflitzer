// the screen behind the menus and the race
#include "shell/gamescreen.h" // first: it replaces the short class of sim/track.h

#include <string.h>

#include "chaos/common.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/input/gameinput.h"
#include "menus/screens.h"
#include "menus/tracklist.h"
#include "menus/widgets.h"
#include "shell/app.h"
#include "shell/controls.h"
#include "shell/library.h"
#include "shell/updates.h"
#include "sim/race.h"

void UpdateInput(); // 0x438ee0

// buffers in a ring, m_next is at 0x08
struct BufferLink {
    char m_unk0x00[0x04];
    int m_type;             // 0x04, 2 = window
    BufferLink* m_next;     // 0x08
    char m_unk0x0c[0x08];
    int m_unk0x14;
    PendingUpdates* m_updates; // 0x18
    char m_unk0x1c[0x34];
    HWND m_window; // 0x50
};

extern Race g_race;
extern int g_pressedKey;          // 0x10dbf74
extern char g_unk0x010db690[]; // 0x10db690, a TBPalette

// GLOBAL: RCRACERS 0x0046ff80
Unk0x0046ff80 g_unk0x0046ff80;

// SYNTHETIC: RCRACERS 0x00409b80
// $E5

// SYNTHETIC: RCRACERS 0x00409b90
// $E2

// SYNTHETIC: RCRACERS 0x00409ba0
// $E4

// SYNTHETIC: RCRACERS 0x00409bb0
// $E3

// FUNCTION: RCRACERS 0x00409bc0
Unk0x0046ff80::Unk0x0046ff80() : m_palette(0, 0)
{
    memset(this, 0, sizeof(*this));
}

Unk0x0046ff80::~Unk0x0046ff80()
{
}

// FUNCTION: RCRACERS 0x00409be0
int TrackScreen::Unk0x00409be0()
{
    Unk0x0046ff80* screen = (Unk0x0046ff80*) this;

    screen->Unk0x00409c10();
    screen->Unk0x00409c60();
    screen->Unk0x00409d60();
    screen->Unk0x00409d70();
    return 1;
}

// FUNCTION: RCRACERS 0x00409c10
void Unk0x0046ff80::Unk0x00409c10()
{
    if (g_race.IsRunning()) {
        if (!Wait(0, 1)) {
            ShowExitDialog(0);
        }
    }
    else if (!Wait(-50, 1)) {
        ShowExitDialog(0);
    }

    UpdateInput();
    SetPointer(0, 0);
}

// FUNCTION: RCRACERS 0x00409c60
void Unk0x0046ff80::Unk0x00409c60()
{
    g_app.Idle();

    if (g_race.m_mode == 4 && (g_unk0x010dbf64 || g_pressedKey || g_unk0x010dbf50 || g_unk0x010dbf54)) {
        g_race.Abort();
    }

    g_race.Draw();

    if (g_race.IsRunning() && g_race.IsFinished()) {
        int result = g_race.GetResult();
        g_race.End();

        switch (result) {
        case 3:
            Exit(1);
            break;
        case 1:
            ShowRaceResults();
            break;
        case 4:
            g_race.Start();
            break;
        case 2:
            break;
        default:
            OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
            break;
        }
    }
    else {
        Message message;
        message.m_id = 0x1001;
        g_input.OnMessage(message);
    }
}

// FUNCTION: RCRACERS 0x00409d60
void Unk0x0046ff80::Unk0x00409d60()
{
    PressControl(0, 0);
}

// FUNCTION: RCRACERS 0x00409d70
void Unk0x0046ff80::Unk0x00409d70()
{
    if (m_hasPalette) {
        ApplyPalette(&m_palette, 6);
        m_hasPalette = 0;
    }

    BufferLink* buffer = (BufferLink*) g_winBuffer;

    if (buffer) {
        do {
            if (buffer->m_updates && (buffer->m_unk0x14 || (buffer->m_type == 2 && buffer->m_window))) {
                buffer->m_updates->Show(buffer);
                buffer->m_updates->Clear();
            }

            buffer = buffer->m_next;
        } while (buffer != (BufferLink*) g_winBuffer && buffer);
    }

    SetPointer(-1, -1);
}

// FUNCTION: RCRACERS 0x00409de0
void TrackScreen::Unk0x00409de0(TBPalette* p_palette)
{
    Unk0x0046ff80* screen = (Unk0x0046ff80*) this;

    screen->m_hasPalette = p_palette != 0;

    if (screen->m_hasPalette) {
        ((PaletteColors*) &screen->m_palette)->CopyColors(p_palette);
        ((PaletteColors*) g_unk0x010db690)->CopyColors(&screen->m_palette);
        ((TBBuffer*) g_winBuffer)->SetPalette(p_palette);
    }
}
