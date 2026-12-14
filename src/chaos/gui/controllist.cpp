// The list of all controls of the library, sorted by page: adding, removing, redrawing and handing
// input to them. Function names invented.

#include <windows.h>

#include "chaos/graph/surface.h"
#include "chaos/input/mouse.h"
#include "shell/controls.h"
#include "shell/windowlib.h"

int __fastcall ClickControl(int p_id, int p_input);
TBHotspot* __fastcall FindNextControl(int p_id, int p_page);
void __fastcall ClickFollowingControls(int p_id, int p_page, unsigned int p_minPage);

// GLOBAL: RCRACERS 0x010dae00
TBHotspot* g_lastControl;

// GLOBAL: RCRACERS 0x010dae04
int g_newControls;

// GLOBAL: RCRACERS 0x010dae10
int g_controlRemoved; // the control that is being handled has been removed

// GLOBAL: RCRACERS 0x010dae18
TBHotspot* g_currentControl;

// FUNCTION: RCRACERS 0x00432cd0
int __fastcall AddControl(TBHotspot* p_control)
{
    int count = 0;

    if (!p_control) {
        return 0;
    }

    if (p_control->m_next) {
        TBHotspot* next;
        do {
            next = p_control->m_next;
            p_control->m_next = 0;
            count += AddControl(p_control);
            p_control = next;
        } while (next);
        return count;
    }

    unsigned int id = 1;
    TBHotspot* control;
    for (control = g_controlList; control; control = control->m_next) {
        if (p_control->m_id == control->m_id) {
            return 0;
        }
        if ((unsigned int) control->m_id >= id) {
            id = control->m_id + 1;
        }
    }

    if (!p_control->m_id) {
        p_control->m_id = id;
    }
    p_control->m_flags |= 2;
    g_newControls = 1;
    if (!p_control->m_surface) {
        p_control->m_surface = (TBBuffer*) g_winBuffer;
    }

    for (control = g_controlList; control; control = control->m_next) {
        if ((unsigned int) control->m_unk0x28 < (unsigned int) p_control->m_unk0x28) {
            break;
        }
        if (control->m_unk0x28 == p_control->m_unk0x28 &&
            (unsigned int) control->m_id < (unsigned int) p_control->m_id) {
            break;
        }
    }

    if (control == g_controlList) {
        p_control->m_previous = 0;
        p_control->m_next = g_controlList;
        if (g_controlList) {
            g_controlList->m_previous = p_control;
        }
        else {
            g_lastControl = p_control;
        }
        g_controlList = p_control;
    }
    else if (control) {
        p_control->m_previous = control->m_previous;
        p_control->m_next = control;
        p_control->m_previous->m_next = p_control;
        p_control->m_next->m_previous = p_control;
    }
    else {
        p_control->m_previous = g_lastControl;
        p_control->m_next = 0;
        g_lastControl->m_next = p_control;
        g_lastControl = p_control;
    }

    return 1;
}

// returns the removed controls as a list of their own
// FUNCTION: RCRACERS 0x00432e00
TBHotspot* __fastcall RemoveControl(int p_id, int p_page)
{
    TBHotspot* removed = 0;
    TBHotspot* tail = 0;
    TBHotspot* control = g_controlList;

    if (control) {
        TBHotspot* next;
        do {
            next = control->m_next;
            if (control->m_id == p_id || (!p_id && p_page && control->m_unk0x28 == p_page)) {
                if (control == g_currentControl) {
                    g_currentControl = control->m_previous;
                    g_controlRemoved = 1;
                }

                if (!control->m_previous) {
                    g_controlList = control->m_next;
                    if (g_controlList) {
                        g_controlList->m_previous = 0;
                    }
                    else {
                        g_lastControl = 0;
                    }
                }
                else if (control->m_next) {
                    control->m_previous->m_next = control->m_next;
                    control->m_next->m_previous = control->m_previous;
                }
                else {
                    TBHotspot* previous = control->m_previous;
                    g_lastControl = previous;
                    previous->m_next = 0;
                }

                if (!tail) {
                    removed = control;
                    tail = control;
                    control->m_previous = 0;
                    control->m_next = 0;
                }
                else {
                    tail->m_next = control;
                    control->m_previous = tail;
                    control->m_next = 0;
                    tail = control;
                }

                if (g_activeButton == control) {
                    g_activeButton = 0;
                }
                if (p_id) {
                    next = 0;
                }
            }
            control = next;
        } while (control);
    }

    return removed;
}

// FUNCTION: RCRACERS 0x00432f00
TBIButton* __fastcall FindButton(int p_id, int p_page)
{
    TBHotspot* control = g_controlList;

    while (control) {
        if (control->m_id == p_id || (!p_id && control->m_unk0x28 == p_page)) {
            break;
        }
        control = control->m_next;
    }

    return (TBIButton*) control;
}

// FUNCTION: RCRACERS 0x00432f20
int __fastcall SetControlFlags(int p_flags, int p_id, int p_page)
{
    TBHotspot* control = FindButton(p_id, p_page);
    if (!control) {
        return 0;
    }

    int previous = control->m_flags;
    p_flags &= ~2;
    do {
        control->m_flags |= p_flags;
        control = control->m_next;
    } while (control && !p_id && control->m_unk0x28 == p_page);

    return previous;
}

// FUNCTION: RCRACERS 0x00432f70
int __fastcall ClearControlFlags(unsigned int p_flags, int p_id, int p_page)
{
    TBHotspot* control = FindButton(p_id, p_page);
    if (!control) {
        return 0;
    }

    int previous = control->m_flags;
    do {
        control->m_flags &= ~(p_flags & ~2);
        control = control->m_next;
    } while (control && !p_id && control->m_unk0x28 == p_page);

    return previous;
}

// FUNCTION: RCRACERS 0x00432fc0
int RedrawControls(int p_redraw, int p_id, int p_page)
{
    TBHotspot* control = FindButton(p_id, p_page);
    if (!control) {
        return 0;
    }

    int previous = control->m_redraw;
    do {
        control->m_redraw = p_redraw;
        control = control->m_next;
    } while (control && !p_id && control->m_unk0x28 == p_page);

    return previous;
}

// handles the input of all controls down to the page p_unk
// FUNCTION: RCRACERS 0x00433000
void __fastcall UpdateDialogs(int p_unk)
{
    if (g_newControls) {
        for (TBHotspot* added = g_controlList; added; added = added->m_next) {
            added->m_flags &= ~2;
        }
        g_newControls = 0;
    }

    TBHotspot* current = g_currentControl;
    int removed = g_controlRemoved;

    if (g_activeButton) {
        TBIButton* button = g_activeButton;
        int inside = 0;
        if (g_mouseBuffer == button->m_surface && button->Contains(g_mouseX, g_mouseY)) {
            inside = 1;
        }
        if (button->m_unk0x2c && button->m_unk0x2c != -3) {
            SetPointer(button->m_unk0x2c, button->m_unk0x28);
        }
        else {
            SetPointer(-4, button->m_unk0x28);
        }
        g_controlRemoved = 0;
        g_currentControl = button;
        if (ClickControl(button->m_id, inside) & 0x100) {
            if (g_currentControl) {
                ClickFollowingControls(0, g_currentControl->m_unk0x28, g_currentControl->m_unk0x28);
            }
            g_currentControl = current;
            g_controlRemoved = removed;
            return;
        }
    }

    unsigned int id = 0;
    int page = 0;
    for (TBHotspot* control = g_controlList;
         control && (unsigned int) control->m_unk0x28 >= (unsigned int) p_unk && !(control->m_flags & 2);
         control = g_currentControl ? g_currentControl->m_next : g_controlList) {
        int over;
        if (g_mouseBuffer == control->m_surface && control->Contains(g_mouseX, g_mouseY)) {
            over = 1;
        }
        else {
            over = 0;
        }

        g_currentControl = control;
        g_controlRemoved = 0;

        if (control->m_unk0x2c && over && !(control->m_flags & 8) &&
            (control->m_unk0x28 != page || (unsigned int) control->m_id > id)) {
            SetPointer(control->m_unk0x2c, control->m_unk0x28);
            page = control->m_unk0x28;
            id = control->m_id;
        }

        if (control != g_activeButton && !(control->m_flags & 8) &&
            ((over && (g_unk0x010dbf50 & 6)) || (control->m_flags & 1))) {
            if (ClickControl(control->m_id, over) & 0x100) {
                if (g_currentControl) {
                    ClickFollowingControls(g_currentControl->m_id, g_currentControl->m_unk0x28,
                                           g_currentControl->m_unk0x28);
                }
                g_currentControl = current;
                g_controlRemoved = removed;
                return;
            }
        }
    }

    g_currentControl = current;
    g_controlRemoved = removed;
}

// FUNCTION: RCRACERS 0x00433240
int __fastcall ClickControl(int p_id, int p_input)
{
    TBHotspot* control = FindButton(p_id, 0);
    if (!control) {
        return 0;
    }

    if (!(control->m_flags & 0x400)) {
        if (control->m_onClick) {
            p_input = ((ChangeHandler) control->m_onClick)((TBIButton*) control, p_input);
        }
        else {
            p_input = control->OnInput(p_input);
        }
    }

    if ((p_input & 0x200) && !g_controlRemoved) {
        if (control->m_onRelease) {
            p_input = ((MenuHandler) control->m_onRelease)(control->m_id, p_input);
        }
        else {
            p_input = control->OnRelease(p_input);
        }
    }

    return p_input;
}

// FUNCTION: RCRACERS 0x004332b0
void __fastcall ClickFollowingControls(int p_id, int p_page, unsigned int p_minPage)
{
    TBHotspot* control = FindNextControl(p_id, p_page);

    while (control && (unsigned int) control->m_unk0x28 >= p_minPage) {
        g_currentControl = control;
        g_controlRemoved = 0;
        if (control->m_flags & 0x200) {
            ClickControl(control->m_id, 0);
        }
        control = g_currentControl ? g_currentControl->m_next : g_controlList;
    }
}

// draws the control p_id or the page p_page, without both all that have to be drawn again
// FUNCTION: RCRACERS 0x00433300
int __fastcall PressControl(int p_id, int p_page)
{
    int count = 0;
    TBBuffer* previous = (TBBuffer*) g_winBuffer;
    TBHotspot* current = g_currentControl;
    int removed = g_controlRemoved;
    TBHotspot* control = g_lastControl;

    while (control) {
        g_currentControl = control;
        g_controlRemoved = 0;

        if ((!p_id && !p_page && (control->m_redraw || (control->m_flags & 0x800))) || p_id == control->m_id ||
            p_page == control->m_unk0x28) {
            if (control->m_redraw) {
                control->m_redraw--;
            }
            if (control->m_surface) {
                control->m_surface->Select();
            }
            if (control->m_draw) {
                control->m_draw(control);
            }
            else {
                control->Draw();
            }
            count++;

            if (p_id) {
                break;
            }
            if ((unsigned int) control->m_unk0x28 < (unsigned int) p_page) {
                break;
            }
            if (g_controlRemoved) {
                control = g_currentControl;
                continue;
            }
        }

        control = control->m_previous;
    }

    g_currentControl = current;
    g_controlRemoved = removed;
    previous->Select();
    return count;
}

// FUNCTION: RCRACERS 0x004333f0
TBHotspot* __fastcall FindNextControl(int p_id, int p_page)
{
    TBHotspot* control = p_id ? FindButton(p_id, 0) : g_controlList;

    if (control) {
        if (!p_page) {
            if (p_id) {
                return control->m_next;
            }
            return g_controlList;
        }

        if (p_id) {
            control = control->m_next;
        }
        for (; control; control = control->m_next) {
            if ((unsigned int) control->m_unk0x28 <= (unsigned int) p_page) {
                break;
            }
        }
        if (control && control->m_unk0x28 == p_page) {
            return control;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00433450
TBHotspot* __fastcall FindControls(TBHotspot* p_list, int p_page, unsigned int p_flags)
{
    TBHotspot* first = 0;
    TBHotspot* last = 0;

    for (TBHotspot* control = p_list; control; control = control->m_next) {
        if ((!p_page || control->m_unk0x28 == p_page) && (!p_flags || (control->m_flags & p_flags))) {
            control->m_nextFound = 0;
            if (last) {
                last->m_nextFound = control;
            }
            if (!first) {
                first = control;
            }
            last = control;
        }
    }

    return first;
}

inline int ContainsPoint(const TBHotspot* p_control, const MousePoint& p_point)
{
    return p_control->Contains(p_point.x, p_point.y);
}

// FUNCTION: RCRACERS 0x004334a0
TBHotspot* __fastcall FindControlUnderMouse(TBHotspot* p_list)
{
    while (p_list) {
        if (g_mouseBuffer == p_list->m_surface && ContainsPoint(p_list, Mouse::m_position)) {
            break;
        }
        p_list = p_list->m_next;
    }

    return p_list;
}

// FUNCTION: RCRACERS 0x004334f0
int MoveControls(TBBuffer* p_from, TBBuffer* p_to)
{
    int count = 0;

    for (TBHotspot* control = g_controlList; control; control = control->m_next) {
        if (control->m_surface == p_from) {
            control->m_surface = p_to;
            count++;
        }
    }

    return count;
}

// FUNCTION: RCRACERS 0x00433510
void __fastcall SetHandlers(int p_id, DrawHandler p_draw, ChangeHandler p_change, MenuHandler p_click)
{
    TBHotspot* control = FindButton(p_id, 0);
    if (control) {
        control->m_draw = (void(__fastcall*)(TBHotspot*)) p_draw;
        control->m_onClick = (void(__fastcall*)(TBIButton*, int)) p_change;
        control->m_onRelease = (void(__fastcall*)(int, int)) p_click;
    }
}

// FUNCTION: RCRACERS 0x00433540
unsigned int TBHotspot::OnInput(unsigned int p_input)
{
    if (g_unk0x010dbf50 & 2) {
        p_input |= 0x200;
    }
    return p_input;
}

// without a handler the window of the page is told
// FUNCTION: RCRACERS 0x00433560
int TBHotspot::OnRelease(int p_flags)
{
    if (m_surface && m_surface->GetWindow()) {
        return SendMessageA(m_surface->GetWindow(), 0x2400, m_id, p_flags);
    }
    return p_flags;
}
