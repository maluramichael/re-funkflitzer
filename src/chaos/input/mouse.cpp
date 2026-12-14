// State of the mouse and the keyboard, built from the window messages, and the shape of the pointer

#include <windows.h>

#include "chaos/graph/tbbuffer.h"
#include "chaos/gui/editbutton.h"
#include "chaos/input/gameinput.h" // the number of declarations orders two reloads in HandleKeyMessage
#include "chaos/input/mouse.h"
#include "chaos/sound/device.h"

struct WinBuffer;

// the character and the virtual key of the last key message
union PendingKey {
    int m_value;
    struct {
        unsigned int m_char : 8;
        int m_code : 24;
    };
};

extern HWND g_window;            // 0x10dbefc
extern HINSTANCE g_instance;     // 0x10dca10
extern WinBuffer* g_winBuffer;   // 0x10dbec8, here the first of the ring of all buffers
extern TBBuffer* g_mouseBuffer;  // 0x10dbf5c, the window under the mouse
extern int g_unk0x010dbf64;      // 0x10dbf64, last key
extern int g_pressedKey;         // 0x10dbf74
extern int g_keyModifiers;       // 0x10dbf7c

// the three static members of Mouse share one guard byte at 0x10dbf18
// GLOBAL: RCRACERS 0x010dbf40
// Mouse::m_pressed
MousePoint Mouse::m_pressed;

// GLOBAL: RCRACERS 0x010dbf20
// Mouse::m_position
MousePoint Mouse::m_position;

// GLOBAL: RCRACERS 0x010dbf88
// Mouse::m_clicked
MousePoint Mouse::m_clicked;

// SYNTHETIC: RCRACERS 0x00438df0
// $E8

// SYNTHETIC: RCRACERS 0x00438e00
// $E4

// SYNTHETIC: RCRACERS 0x00438e10
// $E7

// SYNTHETIC: RCRACERS 0x00438e20
// $E5

// SYNTHETIC: RCRACERS 0x00438e40
// $E13

// SYNTHETIC: RCRACERS 0x00438e50
// $E10

// SYNTHETIC: RCRACERS 0x00438e60
// $E12

// SYNTHETIC: RCRACERS 0x00438e70
// $E11

// SYNTHETIC: RCRACERS 0x00438e90
// $E18

// SYNTHETIC: RCRACERS 0x00438ea0
// $E15

// SYNTHETIC: RCRACERS 0x00438eb0
// $E17

// SYNTHETIC: RCRACERS 0x00438ec0
// $E16

// the compiler's guard byte of the static members above
// GLOBAL: RCRACERS 0x010dbf18
// $S6

// GLOBAL: RCRACERS 0x010dbf10
HCURSOR g_pointerImage;

// GLOBAL: RCRACERS 0x010dbf2c
int g_clickPending;

// GLOBAL: RCRACERS 0x010dbf30
int g_requestedPointer;

// GLOBAL: RCRACERS 0x010dbf34
PendingKey g_pendingKey;

// GLOBAL: RCRACERS 0x010dbf38
TBBuffer* g_pressedBuffer;

// GLOBAL: RCRACERS 0x010dbf48
int g_pendingModifiers;

// GLOBAL: RCRACERS 0x010dbf50
int g_mouseButtons[3];

// GLOBAL: RCRACERS 0x010dbf60
bool g_hasInput;

// GLOBAL: RCRACERS 0x010dbf68
int g_clickTime;

// GLOBAL: RCRACERS 0x010dbf6c
int g_currentPointer;

// GLOBAL: RCRACERS 0x010dbf70
void (*g_unk0x010dbf70)();

// GLOBAL: RCRACERS 0x010dbf80
void (*g_unk0x010dbf80)();

// GLOBAL: RCRACERS 0x010dbf84
int g_unk0x010dbf84;

// GLOBAL: RCRACERS 0x010dbf90
int g_pressTime;

// GLOBAL: RCRACERS 0x010dbf94
HCURSOR g_customCursor;

// GLOBAL: RCRACERS 0x010dbf98
unsigned int g_pointerPriority;

// GLOBAL: RCRACERS 0x010dbf9c
int g_pendingButtons[3];

inline int IsKeyPressed(int p_key)
{
    return (GetAsyncKeyState(p_key) & 0x8000) || (GetKeyState(p_key) & 0x8000);
}

inline void SetModifiers(unsigned char p_altGr, unsigned char p_alt, unsigned char p_control, unsigned char p_shift)
{
    g_pendingModifiers = (p_shift ? 4 : 0) | (p_control ? 1 : 0) | (p_alt ? 2 : 0) | (p_altGr ? 8 : 0)
                         | (g_pendingModifiers & 0x10);
}

// FUNCTION: RCRACERS 0x00438ee0
void UpdateInput()
{
    Mouse::m_position = Mouse::m_pressed;
    g_mouseBuffer = g_pressedBuffer;
    g_unk0x010dbf84 = g_pressTime;
    g_pressTime = 0;
    g_unk0x010dbf4c = g_clickPending;
    g_clickPending = 0;

    for (int i = 0; i < 3; i++) {
        g_mouseButtons[i] = g_pendingButtons[i];
        g_pendingButtons[i] &= 9;
        if (g_pendingButtons[i]) {
            g_pendingButtons[i] |= 8;
        }
    }

    g_pressedKey = g_pendingKey.m_char;
    g_unk0x010dbf64 = g_pendingKey.m_code;
    g_pendingKey.m_value = 0;
    g_keyModifiers = g_pendingModifiers;
    g_pendingModifiers &= ~0x10;

    if (g_mouseButtons[0] || g_mouseButtons[1] || g_mouseButtons[2] || g_pressedKey || g_unk0x010dbf64) {
        g_hasInput = 1;
    } else {
        g_hasInput = 0;
    }

    if (g_unk0x010dbf70) {
        g_unk0x010dbf70();
    }
    if (g_unk0x010dbf80) {
        g_unk0x010dbf80();
    }
}

// FUNCTION: RCRACERS 0x00438fd0
void ResetMouse()
{
    g_pendingKey.m_value = 0;
    g_pendingModifiers = 0;
    g_pendingButtons[0] = 0;
    g_pendingButtons[1] = 0;
    g_pendingButtons[2] = 0;
}

// FUNCTION: RCRACERS 0x00438ff0
void __fastcall GetMousePos(TBBuffer* p_buffer, int* p_x, int* p_y)
{
    POINT point = Mouse::m_position;

    if (g_mouseBuffer != p_buffer) {
        if (g_mouseBuffer) {
            point.x -= g_mouseBuffer->m_originX;
            point.y -= g_mouseBuffer->m_originY;
        }

        if ((!g_mouseBuffer || g_mouseBuffer->GetWindow()) && (!p_buffer || p_buffer->GetWindow())) {
            HWND window;
            if (!g_mouseBuffer || !(window = g_mouseBuffer->GetWindow())) {
                window = g_window;
            }
            ClientToScreen(window, &point);
            ScreenToClient(p_buffer ? p_buffer->GetWindow() : 0, &point);
        }

        if (p_buffer) {
            point.x += p_buffer->m_originX;
            point.y += p_buffer->m_originY;
        }
    }

    *p_x = point.x;
    *p_y = point.y;
}

// FUNCTION: RCRACERS 0x004390e0
void __fastcall ForgetBuffer(TBBuffer* p_buffer)
{
    if (p_buffer) {
        if (g_mouseBuffer == p_buffer) {
            Mouse::m_position.x -= g_mouseBuffer->m_originX;
            Mouse::m_position.y -= g_mouseBuffer->m_originY;
            if (g_mouseBuffer->GetWindow()) {
                ClientToScreen(g_mouseBuffer->GetWindow(), &Mouse::m_position);
            }
            g_mouseBuffer = 0;
        }

        if (g_pressedBuffer == p_buffer) {
            Mouse::m_pressed.x -= g_pressedBuffer->m_originX;
            Mouse::m_pressed.y -= g_pressedBuffer->m_originY;
            if (g_pressedBuffer->GetWindow()) {
                ClientToScreen(g_pressedBuffer->GetWindow(), &Mouse::m_pressed);
            }
            g_pressedBuffer = 0;
        }

        if (g_unk0x010dbf78 == p_buffer) {
            Mouse::m_clicked.x -= g_unk0x010dbf78->m_originX;
            Mouse::m_clicked.y -= g_unk0x010dbf78->m_originY;
            if (g_unk0x010dbf78->GetWindow()) {
                ClientToScreen(g_unk0x010dbf78->GetWindow(), &Mouse::m_clicked);
            }
            g_unk0x010dbf78 = 0;
        }
    }
}

// FUNCTION: RCRACERS 0x004391f0
bool __fastcall SetMousePos(int p_x, int p_y)
{
    bool moved = SetCursorPos(p_x, p_y) != 0;

    if (moved) {
        POINT point;
        point.x = p_x;
        point.y = p_y;
        if (g_window) {
            ScreenToClient(g_window, &point);
        }
        HandleKeyMessage(g_window, WM_MOUSEMOVE, 0x8000, MAKELONG(point.x, point.y));
    }

    return moved;
}

// FUNCTION: RCRACERS 0x00439270
int SetPointer(int p_pointer, unsigned int p_priority)
{
    if (p_pointer == -3) {
        if (g_currentPointer) {
            return g_currentPointer;
        }
        return p_pointer;
    }

    if (p_pointer == -1) {
        p_pointer = g_requestedPointer;
    }

    if (p_priority >= g_pointerPriority) {
        g_pointerPriority = p_priority;
        g_requestedPointer = p_pointer;
    }

    if (p_priority == 0xffffffff) {
        if (p_pointer != g_currentPointer || (p_pointer == -6 && g_pointerImage != g_customCursor)) {
            g_currentPointer = p_pointer;
            HCURSOR cursor;

            switch ((unsigned int) p_pointer) {
            case 0xfffffffa:
                cursor = g_customCursor;
                if (!cursor) {
                    return 0;
                }
                break;
            case 0:
                if (GetCapture() == g_window) {
                    ReleaseCapture();
                }
                g_pointerImage = 0;
                return 2;
            case 0xfffffffb:
                cursor = LoadCursorA(0, IDC_WAIT);
                break;
            default:
                cursor = LoadCursorA(g_instance, MAKEINTRESOURCE(p_pointer));
                if (!cursor) {
                    return 0;
                }
                break;
            case 0xfffffffe:
                cursor = 0;
                break;
            case 0xfffffffc:
                cursor = LoadCursorA(0, IDC_ARROW);
                break;
            }

            g_pointerImage = cursor;
            if (!g_unk0x010dbee4) {
                SetCapture(g_window);
            }
            SetCursor(g_pointerImage);
        }

        g_pointerPriority = 0;
        return 2;
    }

    return (p_pointer == g_requestedPointer) + 1;
}

// FUNCTION: RCRACERS 0x004393a0
int __fastcall SetCursorShape(HCURSOR p_cursor, int p_priority)
{
    if ((unsigned int) p_priority >= g_pointerPriority) {
        g_customCursor = p_cursor;
        SetPointer(-6, p_priority);
    }

    if (!p_cursor) {
        return 0;
    }

    return (p_cursor == g_customCursor) + 1;
}

// FUNCTION: RCRACERS 0x004393e0
void HandleKeyMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    POINT point;

    // a mouse message of the main window goes to the child window under the pointer
    if ((p_wParam == 0x8000 || GetCapture() == g_window) && p_window == g_window && p_message >= WM_MOUSEMOVE
        && p_message <= WM_MBUTTONDBLCLK) {
        point.x = (short) LOWORD(p_lParam);
        point.y = (short) HIWORD(p_lParam);
        // stays the main window when the point lies outside
        p_window = g_window;

        if (point.x >= 0 && point.y >= 0) {
            p_window = ChildWindowFromPoint(g_window, point);
            if (p_wParam == 0x8000 && GetActiveWindow() != g_window) {
                p_window = GetActiveWindow();
            }
            if (p_window) {
                ClientToScreen(g_window, &point);
                ScreenToClient(p_window, &point);
                p_lParam = MAKELONG(point.x, point.y);
            } else {
                p_window = g_window;
            }
        }
    }

    // where a button went down, the same three for the window frame and the client area
    TBBuffer* buffer;
    int y;
    int x;

    switch (p_message) {
    case WM_SETCURSOR:
        if (g_pointerImage) {
            SetCursor(g_pointerImage);
        }
        return;
    case WM_NCMOUSEMOVE:
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONUP:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONUP:
    case WM_NCRBUTTONDBLCLK:
    case WM_NCMBUTTONDOWN:
    case WM_NCMBUTTONUP:
    case WM_NCMBUTTONDBLCLK: {
        if (p_window == g_window) {
            x = 0;
            y = 0;
            buffer = 0;
        } else {
            point.x = (short) LOWORD(p_lParam);
            point.y = (short) HIWORD(p_lParam);
            ScreenToClient(g_window, &point);
            x = point.x;
            y = point.y;
            buffer = 0;
        }
        goto pressed;
    }
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK: {
        x = (short) LOWORD(p_lParam);
        y = (short) HIWORD(p_lParam);
        buffer = (TBBuffer*) g_winBuffer;

        while (buffer) {
            int originX = buffer->m_originX;
            int originY = buffer->m_originY;
            if ((buffer->GetWindow() == p_window || buffer->m_type == 3) && originX + x >= 0
                && originX + x < buffer->m_width && originY + y >= 0 && originY + y < buffer->m_height) {
                x += originX;
                y += originY;
                break;
            }
            buffer = buffer->m_next;
            if (buffer == (TBBuffer*) g_winBuffer) {
                buffer = 0;
            }
        }

        if (!buffer && p_window != g_window) {
            point.x = (short) LOWORD(p_lParam);
            point.y = (short) HIWORD(p_lParam);
            ClientToScreen(p_window, &point);
            ScreenToClient(g_window, &point);
            x = point.x;
            y = point.y;
            buffer = 0;
        }

        if (p_message != WM_MOUSEMOVE) {
            Mouse::m_clicked.x = x;
            Mouse::m_clicked.y = y;
            g_unk0x010dbf78 = buffer;
            g_clickTime = GetMessageTime();
            g_clickPending = 1;
        }
    pressed:
        Mouse::m_pressed.x = x;
        Mouse::m_pressed.y = y;
        g_pressedBuffer = buffer;
        g_pressTime = GetMessageTime();
        break;
    }
    }

    switch (p_message) {
    case WM_CHAR:
    case WM_SYSCHAR:
        if (p_lParam & 0x40000000) {
            g_pendingModifiers |= 0x10;
        } else {
            g_pendingModifiers &= ~0x10;
        }
        g_pendingKey.m_char = p_wParam;
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (p_wParam == VK_CANCEL) {
            Trace("User break key has been pressed.");
        }
        if (p_lParam & 0x40000000) {
            g_pendingModifiers |= 0x10;
        } else {
            g_pendingModifiers &= ~0x10;
        }
        g_pendingKey.m_value = p_wParam << 8;
    case WM_KEYUP:
    case WM_SYSKEYUP: {
        int shift = IsKeyPressed(VK_SHIFT);
        int control = IsKeyPressed(VK_CONTROL);
        int alt = IsKeyPressed(VK_MENU);
        int altGr = IsKeyPressed(VK_RMENU);
        SetModifiers(altGr, alt, control, shift);
        break;
    }
    case WM_LBUTTONDOWN:
        g_pendingButtons[0] = 3;
        break;
    case WM_LBUTTONDBLCLK:
        g_pendingButtons[0] = 5;
        break;
    case WM_NCLBUTTONUP:
    case WM_LBUTTONUP:
        g_pendingButtons[0] &= ~9;
        break;
    case WM_MBUTTONDBLCLK:
        g_pendingButtons[2] = 5;
        break;
    case WM_MBUTTONDOWN:
        g_pendingButtons[2] = 3;
        break;
    case WM_NCMBUTTONUP:
    case WM_MBUTTONUP:
        g_pendingButtons[2] &= ~9;
        break;
    case WM_RBUTTONDBLCLK:
        g_pendingButtons[1] = 5;
        break;
    case WM_RBUTTONDOWN:
        g_pendingButtons[1] = 3;
        break;
    case WM_NCRBUTTONUP:
    case WM_RBUTTONUP:
        g_pendingButtons[1] &= ~9;
        break;
    }
}
