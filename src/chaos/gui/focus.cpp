// the control that the keys work on: moving the focus and the mouse pointer to it, names invented
#include <windows.h>

#include "chaos/graph/tbbuffer.h"
#include "chaos/input/mouse.h"
#include "shell/controls.h"

struct WinBuffer;

TBIButton* __fastcall FindButton(int p_id, int p_page);           // 0x432f00
TBHotspot* __fastcall FindControlUnderMouse(TBHotspot* p_list);   // 0x4334a0
int __fastcall ClickControl(int p_id, int p_input);               // 0x433240
TBHotspot* __fastcall FindFirstControl(int p_page);               // 0x43c260
int __fastcall NextControl(int p_page, unsigned int p_flags);     // 0x43c2e0
int __fastcall FindControlInDirection(int p_page, int p_dx, int p_dy, unsigned int p_flags); // 0x43c410

extern HWND g_window;               // 0x10dbefc
extern WinBuffer* g_winBuffer;      // 0x10dbec8, here the first of the ring of all buffers
extern TBBuffer* g_mouseBuffer;     // 0x10dbf5c, the window under the mouse
extern TBBuffer* g_pressedBuffer;   // 0x10dbf38
extern int g_clickTime;             // 0x10dbf68
extern int g_unk0x010dbf84;

// GLOBAL: RCRACERS 0x010dadfc
int g_focusControl;

// gives the control p_id the focus, 0x10 and 0x20 are the flags of the default and the cancel control;
// returns the focus before
// FUNCTION: RCRACERS 0x0043bda0
int __fastcall ShowControl(int p_id, unsigned char p_moveMouse)
{
    int previous = g_focusControl;

    if (p_id) {
        TBHotspot* control;

        if (p_id == 0x10 || p_id == 0x20) {
            TBHotspot* focus;
            if (!previous || !(focus = FindButton(previous, 0)) ||
                !(control = FindControls(g_controlList, focus->m_unk0x28, p_id))) {
                control = FindControls(g_controlList, 0, p_id);
                if (!control) {
                    return previous;
                }
            }
            p_id = control->m_id;
        } else {
            control = FindButton(p_id, 0);
            if (!control) {
                return previous;
            }
        }

        if (p_moveMouse) {
            if (g_activeButton && g_activeButton->m_id != p_id) {
                ClickControl(g_activeButton->m_id, 2);
            }

            POINT point;
            point.x = control->m_x + control->m_width / 2;
            point.y = control->m_y + control->m_height / 2;

            TBBuffer* surface = control->m_surface;
            if (surface) {
                point.x -= surface->m_originX;
                point.y -= surface->m_originY;
            }
            if (control->m_surface && control->m_surface->GetWindow()) {
                ClientToScreen(control->m_surface->GetWindow(), &point);
            }

            SetMousePos(point.x, point.y);
            ClickControl(p_id, 4);
        }

        g_focusControl = p_id;
    }

    return previous;
}

// the control a key leads to, p_flags say what may happen on the way
// FUNCTION: RCRACERS 0x0043bed0
int __fastcall FindKeyControl(int p_key, unsigned int p_flags)
{
    int id = 0;
    TBHotspot* control = FindControlUnderMouse(g_controlList);
    int page = control ? control->m_unk0x28 : 0;

    for (; control; control = FindControlUnderMouse(control->m_next)) {
        if (control->m_unk0x28 != page) {
            control = 0;
            break;
        }
        if ((control->m_flags & 0x8c) == 0x80) {
            break;
        }
    }

    if (control && (p_flags & 0x800)) {
        g_focusControl = control->m_id;
    }

    if ((p_flags & 0x1000) && g_activeButton && (g_activeButton->m_flags & 0x80)) {
        g_focusControl = g_activeButton->m_id;
    }

    if (p_flags & 0x2000) {
        HWND window = GetActiveWindow();
        if (window == g_window) {
            window = GetWindow(window, GW_CHILD);
        }

        TBHotspot* found = 0;
        while (window) {
            if (found) {
                break;
            }

            TBBuffer* buffer = (TBBuffer*) g_winBuffer;
            while (buffer && !found) {
                if (buffer->GetWindow() == window) {
                    for (found = g_controlList; found; found = found->m_next) {
                        if (found->m_surface == buffer && (found->m_flags & 0x8c) == 0x80) {
                            break;
                        }
                    }
                }
                buffer = buffer->m_next;
                if (buffer == (TBBuffer*) g_winBuffer) {
                    break;
                }
            }
            window = GetWindow(window, GW_HWNDNEXT);
        }

        if (found) {
            if (!FindButton(g_focusControl, 0) || found->m_surface != FindButton(g_focusControl, 0)->m_surface) {
                TBHotspot* target = FindControls(g_controlList, found->m_unk0x28, 0x10);
                if (!target) {
                    target = FindFirstControl(found->m_unk0x28);
                }
                if (!target) {
                    target = found;
                }
                g_focusControl = target->m_id;
                control = target;
            }
        }
    }

    if (FindButton(g_focusControl, 0)) {
        page = FindButton(g_focusControl, 0)->m_unk0x28;
    }
    else if (!page && g_controlList) {
        page = g_controlList->m_unk0x28;
    }

    switch (p_key) {
    case 0xd:
        if (!control) {
            control = FindControls(g_controlList, page, 0x10);
        }
        if (control) {
            id = control->m_id;
        }
        break;
    case 0x1b: {
        TBHotspot* cancel = FindControls(g_controlList, page, 0x20);
        if (cancel) {
            id = cancel->m_id;
        }
        break;
    }
    case 9:
        id = NextControl(page, p_flags);
        break;
    case 0x26:
        id = FindControlInDirection(page, 0, -1, p_flags);
        break;
    case 0x28:
        id = FindControlInDirection(page, 0, 1, p_flags);
        break;
    case 0x25:
        id = FindControlInDirection(page, -1, 0, p_flags);
        break;
    case 0x27:
        id = FindControlInDirection(page, 1, 0, p_flags);
        break;
    case 1:
        id = g_focusControl;
        break;
    }

    if (id && (p_flags & 0x4000)) {
        ShowControl(id, 1);
        Mouse::m_position = Mouse::m_pressed;
        g_mouseBuffer = g_pressedBuffer;
    }

    if (p_flags & 0x18000) {
        g_mouseButtons[0] |= 2;
        if (p_flags & 0x10000) {
            g_mouseButtons[0] |= 4;
        }
        Mouse::m_clicked = Mouse::m_position;
        g_unk0x010dbf78 = g_mouseBuffer;
        g_clickTime = g_unk0x010dbf84;
        g_unk0x010dbf4c = 1;
    }

    if (id) {
        g_focusControl = id;
    }

    return id;
}

// chains the focusable controls of p_page (0 = all) by m_nextFound, sorted by page, m_unk0x38 and id
// FUNCTION: RCRACERS 0x0043c260
TBHotspot* __fastcall FindFirstControl(int p_page)
{
    TBHotspot* first = 0;

    for (TBHotspot* control = g_controlList; control; control = control->m_next) {
        if ((!p_page || control->m_unk0x28 == p_page) && (control->m_flags & 0x80)) {
            TBHotspot* previous = 0;
            TBHotspot* next;

            for (next = first; next; next = next->m_nextFound) {
                if ((unsigned int) control->m_unk0x28 < (unsigned int) next->m_unk0x28) {
                    break;
                }
                if (control->m_unk0x28 == next->m_unk0x28) {
                    if ((unsigned int) control->m_unk0x38 < (unsigned int) next->m_unk0x38) {
                        break;
                    }
                    if (control->m_unk0x38 == next->m_unk0x38 && (unsigned int) control->m_id < (unsigned int) next->m_id) {
                        break;
                    }
                }
                previous = next;
            }

            control->m_nextFound = next;
            if (previous) {
                previous->m_nextFound = control;
            }
            else {
                first = control;
            }
        }
    }

    return first;
}

// the control after the focus in that order, before it with flag 4; returns its id, 0 = none
// FUNCTION: RCRACERS 0x0043c2e0
int __fastcall NextControl(int p_page, unsigned int p_flags)
{
    int current = g_focusControl;
    if (p_flags & 0x100) {
        p_page = 0;
    }
    else if (!p_page) {
        return 0;
    }

    TBHotspot* focus = FindButton(current, 0);
    TBHotspot* first = FindFirstControl(p_page);

    if (!first) {
        return 0;
    }
    if (!first->m_nextFound) {
        return first->m_id;
    }

    while (focus) {
        TBHotspot* found;
        for (found = first; found; found = found->m_nextFound) {
            if (found == focus) {
                break;
            }
        }
        if (found) {
            break;
        }

        TBHotspot* next = focus->m_next;
        if (!(p_flags & 0x100) && next && next->m_unk0x28 != focus->m_unk0x28) {
            next = 0;
        }
        focus = next;
    }

    if (focus || (p_flags & 0x400)) {
        TBHotspot* control = focus;

        while (!(p_flags & 4)) {
            if (!control || !(control = control->m_nextFound)) {
                if (!(p_flags & 0x400)) {
                    return 0;
                }
                control = first;
            }
            if (control == focus) {
                return 0;
            }
            if (!(control->m_flags & 8) &&
                (!(p_flags & 0x200) || (focus && control->m_unk0x38 == focus->m_unk0x38))) {
                return control->m_id;
            }
        }

        control = focus;
        while (p_flags & 4) {
            if (control == first) {
                if (!(p_flags & 0x400)) {
                    return 0;
                }
                control = 0;
            }

            TBHotspot* previous = first;
            while (previous->m_nextFound != control) {
                previous = previous->m_nextFound;
            }
            control = previous;

            if (control == focus) {
                return 0;
            }
            if (!(control->m_flags & 8) &&
                (!(p_flags & 0x200) || (focus && control->m_unk0x38 == focus->m_unk0x38))) {
                return control->m_id;
            }
        }
    }

    return 0;
}

// the nearest focusable control from the focus in the direction p_dx/p_dy, returns its id
// FUNCTION: RCRACERS 0x0043c410
int __fastcall FindControlInDirection(int p_page, int p_dx, int p_dy, unsigned int p_flags)
{
    int id = g_focusControl;
    if (p_flags & 0x100) {
        p_page = 0;
    }
    else if (!p_page) {
        return 0;
    }

    TBHotspot* focus = FindButton(id, 0);
    if (!focus) {
        return 0;
    }

    TBHotspot* best = 0;
    unsigned int bestDistance = 0xffffffff;
    POINT from;
    from.x = focus->m_x + focus->m_width / 2;
    from.y = focus->m_y + focus->m_height / 2;

    for (TBHotspot* control = g_controlList; control; control = control->m_next) {
        if (control != focus && (control->m_flags & 0x80) &&
            (!p_page || control->m_unk0x28 == focus->m_unk0x28) &&
            (control->m_unk0x28 == focus->m_unk0x28 || control->m_surface == focus->m_surface) &&
            (!(p_flags & 0x200) || control->m_unk0x38 == focus->m_unk0x38)) {
            int centerX = control->m_x + control->m_width / 2;
            int centerY = control->m_y + control->m_height / 2;

            int distance = p_dx ? (centerX - from.x) * p_dx : (centerY - from.y) * p_dy;
            if (!distance) {
                distance = p_dx ? (centerY - from.y) * p_dx : (centerX - from.x) * p_dy;
            }

            if (distance >= 0) {
                if (p_dy && (control->m_x > from.x || control->m_x + control->m_width < from.x)) {
                    distance += (centerX - from.x) * (centerX - from.x);
                }
                else if (p_dx && (control->m_y > from.y || control->m_y + control->m_height < from.y)) {
                    distance += (centerY - from.y) * (centerY - from.y);
                }

                if ((unsigned int) distance < bestDistance) {
                    bestDistance = distance;
                    best = control;
                }
            }
        }
    }

    return best ? best->m_id : 0;
}
