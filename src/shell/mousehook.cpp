// hands the mouse over the game window to the input manager, also outside its client area

#include <windows.h>

#include "chaos/input/gameinput.h"
#include "shell/app.h"
#include "shell/controls.h"
#include "shell/library.h"
#include "chaos/input/mouse.h"

// GLOBAL: RCRACERS 0x00471a4c
int g_swapMouseButtons; // buttons of the mouse swapped in Windows

// GLOBAL: RCRACERS 0x0046ff74
HHOOK g_mouseHook;

// GLOBAL: RCRACERS 0x0046ff78
int g_leftButtonDown; // the press was on the window

// GLOBAL: RCRACERS 0x0046ff7c
int g_rightButtonDown;

LRESULT CALLBACK MouseHookProc(int p_code, WPARAM p_wParam, LPARAM p_lParam); // 0x406570
void __fastcall ForwardMouse(POINT* p_point);                                 // 0x4066c0

// FUNCTION: RCRACERS 0x00406540
void Unk0x0046ff70::Init()
{
    g_rightButtonDown = 0;
    g_leftButtonDown = 0;
    g_mouseHook = SetWindowsHookExA(WH_MOUSE, MouseHookProc, 0, GetCurrentThreadId());
}

// FUNCTION: RCRACERS 0x00406570
LRESULT CALLBACK MouseHookProc(int p_code, WPARAM p_wParam, LPARAM p_lParam)
{
    MOUSEHOOKSTRUCT* info = (MOUSEHOOKSTRUCT*) p_lParam;
    if (p_code == HC_ACTION && g_window) {
        POINT point = info->pt;
        if (ScreenToClient(g_window, &point)) {
            int inside =
                GetFocus() && (g_mouseX || g_mouseY)
                    ? (info->hwnd == g_window
                           ? info->wHitTestCode == HTCLIENT
                           : info->hwnd == g_mainWin.m_window &&
                                 (info->wHitTestCode == HTCLIENT || info->wHitTestCode == HTNOWHERE ||
                                  info->wHitTestCode == HTBOTTOMLEFT))
                    : 0;

            switch (p_wParam) {
            case WM_NCMOUSEMOVE:
            case WM_MOUSEMOVE:
                ForwardMouse(&point);
                break;
            case WM_NCLBUTTONDOWN:
            case WM_LBUTTONDOWN:
                if (inside) {
                    g_leftButtonDown = 1;
                    ForwardMouse(&point);
                }
                break;
            case WM_NCLBUTTONUP:
            case WM_LBUTTONUP:
                g_leftButtonDown = 0;
                ForwardMouse(&point);
                break;
            case WM_NCRBUTTONDOWN:
            case WM_RBUTTONDOWN:
                if (inside) {
                    g_rightButtonDown = 1;
                    ForwardMouse(&point);
                }
                break;
            case WM_NCRBUTTONUP:
            case WM_RBUTTONUP:
                g_rightButtonDown = 0;
                ForwardMouse(&point);
                break;
            }
        }
    }
    return CallNextHookEx(g_mouseHook, p_code, p_wParam, p_lParam);
}

// FUNCTION: RCRACERS 0x004066c0
void __fastcall ForwardMouse(POINT* p_point)
{
    unsigned int buttons = 0;
    if (g_swapMouseButtons) {
        if (GetAsyncKeyState(VK_LBUTTON)) {
            buttons = 2;
        }
        if (GetAsyncKeyState(VK_RBUTTON)) {
            buttons |= 1;
        }
    } else {
        if (GetAsyncKeyState(VK_LBUTTON)) {
            buttons = 1;
        }
        if (GetAsyncKeyState(VK_RBUTTON)) {
            buttons |= 2;
        }
    }
    if (!g_leftButtonDown) {
        buttons &= ~1;
    }
    if (!g_rightButtonDown) {
        buttons &= ~2;
    }
    g_input.SetMouseState(p_point->x, p_point->y, buttons);
}

// FUNCTION: RCRACERS 0x00406740
void Unk0x0046ff70::Shutdown()
{
    if (g_mouseHook) {
        UnhookWindowsHookEx(g_mouseHook);
        g_mouseHook = 0;
    }
}
