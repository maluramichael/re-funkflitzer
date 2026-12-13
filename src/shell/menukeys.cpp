// keys of the menus
#include "chaos/gui/editbutton.h"
#include "menus/widgets.h"
#include "shell/controls.h"
#include "shell/library.h"
#include "sim/race.h"

int __fastcall FindKeyControl(int p_key, unsigned int p_flags); // 0x43bed0
TBHotspot* __fastcall FindControlUnderMouse(TBHotspot* p_list);  // 0x4334a0
void UpdateInput();                                             // 0x438ee0

extern Race g_race;
extern int g_keyModifiers; // 0x10dbf7c

// FUNCTION: RCRACERS 0x00409660
void HandleMenuKeys()
{
    if (g_activeButton && (g_activeButton->m_flags & 0x80)) {
        ShowControl(g_activeButton->m_id, 0);
    }

    if (!g_race.IsRunning()) {
        if (g_activeButton && (g_activeButton->m_type == 4 || g_activeButton->m_type == 0x41) &&
            (g_unk0x010dbf64 == 0x25 || g_unk0x010dbf64 == 0x27)) {
            return;
        }

        if (g_unk0x010dbf64 == 0xd && g_activeButton &&
            (g_activeButton->m_type == 4 || g_activeButton->m_type == 0x41)) {
            ShowControl(0x10, 1);
        }

        int id = FindKeyControl(g_unk0x010dbf64, g_keyModifiers | 0x400);
        TBHotspot* control = FindControlUnderMouse(g_controlList);

        if (g_unk0x010dbf64 != 0xd || !control || !(control->m_flags & 0x80)) {
            ShowControl(id, 1);
        }

        if (id && (g_unk0x010dbf64 == 0xd || g_unk0x010dbf64 == 0x1b)) {
            Wait(0, 0);
            UpdateInput();
            g_unk0x010dbf50 = 2;
        }
    }
}
