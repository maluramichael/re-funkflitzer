// the message loop of the library, also used to wait
#include <windows.h>

#include "menus/widgets.h"

int SetPointer(int p_pointer, unsigned int p_priority); // 0x439270
int PauseSound(int p_sound, int p_pause);               // 0x440b70, -1 = all
void StopDeviceSound(int p_sound);                      // 0x440a60, -1 = all
void StopSoundStreams();                                // 0x440e60

extern HWND g_window;       // 0x10dbefc
extern int g_unk0x010dca14; // exit code
extern int g_unk0x010dbef8; // the pointer that was set while the window was painted

extern HACCEL g_accelerators; // 0x10dbee8

extern HWND g_activeDialog; // 0x10dbf0c

// GLOBAL: RCRACERS 0x010dca18
unsigned int g_waitEnd;

// keys of the dialog and the accelerators first
static inline void HandleMessage(MSG* p_message)
{
    if ((!g_activeDialog || !IsDialogMessageA(g_activeDialog, p_message)) &&
        (!g_accelerators || !g_window || !TranslateAcceleratorA(g_window, g_accelerators, p_message))) {
        TranslateMessage(p_message);
        DispatchMessageA(p_message);
    }
}

// p_time < 0: that long after the end of the last wait. Stops while the window is minimized if
// p_iconified is set; returns 0 once the program ends
// FUNCTION: RCRACERS 0x0043aaf0
int __fastcall Wait(int p_time, int p_iconified)
{
    if (p_time >= 0) {
        g_waitEnd = timeGetTime() + p_time;
    }
    else {
        g_waitEnd = (g_waitEnd > (unsigned int) -p_time ? g_waitEnd : timeGetTime()) - p_time;
    }

    MSG message;
    message.message = 0;
    int paused = 0;

    do {
        if (PeekMessageA(&message, 0, 0, 0, PM_REMOVE)) {
            HandleMessage(&message);
        }
        else if (p_iconified && g_window && (!GetActiveWindow() || IsIconic(g_window))) {
            StopSoundStreams();
            StopDeviceSound(-1);
            PauseSound(-1, 1);
            paused = 1;

            if (GetMessageA(&message, 0, 0, 0)) {
                HandleMessage(&message);
            }
        }
        else {
            if (paused) {
                int pointer = SetPointer(-3, -1);
                SetPointer(-5, -1);
                PauseSound(-1, 0);
                paused = 0;
                SetPointer(pointer, -1);
            }
            if (timeGetTime() >= g_waitEnd) {
                break;
            }
        }
    } while (message.message != WM_QUIT);

    if (message.message == WM_QUIT) {
        g_unk0x010dca14 = message.wParam;
    }
    if (g_unk0x010dbef8) {
        SetPointer(g_unk0x010dbef8, -1);
        g_unk0x010dbef8 = 0;
    }
    g_waitEnd = timeGetTime();

    return g_window && message.message != WM_QUIT;
}
