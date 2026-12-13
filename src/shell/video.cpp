// the AVI player of the intro and the parts of the program around it

#include <windows.h>
#include <mmsystem.h>
#include <digitalv.h>
#include <stdio.h>
#include <string.h>

#include "chaos/io/file.h"

#include "shell/app.h"
#include "shell/controls.h"
#include "shell/library.h"
#include "menus/screens.h"
#include "sim/track.h"

int __fastcall HideForVideo(HWND p_window);      // 0x404fb0
int __fastcall RestoreAfterVideo(HWND p_window); // 0x405010

extern HCURSOR g_cursor;      // 0x46ff34
extern HCURSOR g_videoCursor; // 0x46ff30
extern char g_appName[];      // 0x46fb24
extern char g_cdPath[];       // 0x46fd08

bool __fastcall PlayVideoFile(const char* p_file, int p_flags); // 0x4050c0

// GLOBAL: RCRACERS 0x0046ff40
BOOL g_wasVisible;

// GLOBAL: RCRACERS 0x0046ff48
MCIDEVICEID g_videoDevice;

// GLOBAL: RCRACERS 0x0046ff4c
int g_videoResult;

// GLOBAL: RCRACERS 0x0046ff50
UINT g_videoTimer;

// GLOBAL: RCRACERS 0x00471b08
int g_musicTrack;

int __fastcall RealizeVideoPalette(HWND p_window);
LRESULT CALLBACK VideoWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);
int __fastcall Subclass(HWND p_window, WNDPROC p_proc);
void __fastcall Unsubclass(HWND p_window);
void FlushInput();
int __fastcall HandleVideoMessage(MSG* p_message);

// FUNCTION: RCRACERS 0x00404990
char* __fastcall ToUpper(char* p_string)
{
    _strupr(p_string);
    for (char* p = p_string; *p; p++) {
        int c = (unsigned char) *p;
        if (c >= 0xe0 && c <= 0xff) {
            *p = c - 0x20;
        }
    }
    return p_string;
}

// FUNCTION: RCRACERS 0x004049d0
int __fastcall RealizeVideoPalette(HWND p_window)
{
    return mciSendCommandA(g_videoDevice, MCI_REALIZE, MCI_DGV_REALIZE_NORM | MCI_WAIT, 0) == 0;
}

// FUNCTION: RCRACERS 0x004049f0
LRESULT CALLBACK VideoWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    if (p_message == WM_QUERYNEWPALETTE) {
        return RealizeVideoPalette(p_window);
    }
    WNDPROC proc = (WNDPROC) GetPropA(p_window, "oldproc");
    if (proc) {
        return CallWindowProcA(proc, p_window, p_message, p_wParam, p_lParam);
    }
    return DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
}

// FUNCTION: RCRACERS 0x00404a50
int __fastcall Subclass(HWND p_window, WNDPROC p_proc)
{
    HANDLE old = (HANDLE) SetWindowLongA(p_window, GWL_WNDPROC, (LONG) p_proc);
    SetPropA(p_window, "oldproc", old);
    return 1;
}

// FUNCTION: RCRACERS 0x00404a80
void __fastcall Unsubclass(HWND p_window)
{
    HANDLE old = GetPropA(p_window, "oldproc");
    if (old) {
        SetWindowLongA(p_window, GWL_WNDPROC, (LONG) old);
    }
    RemovePropA(p_window, "oldproc");
}

// FUNCTION: RCRACERS 0x00404ab0
void FlushInput()
{
    MSG message;
    while (PeekMessageA(&message, 0, WM_CLOSE, WM_CLOSE, PM_REMOVE)) {
    }
    while (PeekMessageA(&message, 0, WM_LBUTTONDOWN, WM_LBUTTONDOWN, PM_REMOVE)) {
    }
    while (PeekMessageA(&message, 0, WM_CHAR, WM_CHAR, PM_REMOVE)) {
    }
    while (PeekMessageA(&message, 0, MM_MCINOTIFY, MM_MCINOTIFY, PM_REMOVE)) {
    }
    while (PeekMessageA(&message, 0, WM_QUIT, WM_QUIT, PM_REMOVE)) {
    }
}

inline void CenterVideo(RECT* p_dest, const RECT& p_client, int p_width, int p_height)
{
    p_dest->left = (p_client.right - p_client.left) / 2 - p_width / 2 + p_client.left;
    p_dest->right = p_width;
    p_dest->top = (p_client.bottom - p_client.top) / 2 - p_height / 2 + p_client.top;
    p_dest->bottom = p_height;
}

// p_flags: 1 full screen, 2 fill the window, 4 keep the proportions, 8 double size, 0x10 wait,
// 0x20 repeat
// FUNCTION: RCRACERS 0x00404bb0
int __fastcall PlayVideo(HINSTANCE p_instance, HWND p_window, const char* p_file, const char* p_title,
                         HCURSOR p_cursor, int p_flags, UINT p_timeout)
{
    g_videoResult = 0;
    LONG oldCursor = SetClassLongA(p_window, GCL_HCURSOR, (LONG) p_cursor);
    Subclass(p_window, VideoWindowProc);

    MCI_DGV_OPEN_PARMSA open;
    MCI_GENERIC_PARMS close;
    open.lpstrElementName = (LPSTR) p_file;
    open.dwStyle = 0;
    open.hWndParent = 0;
    if (!mciSendCommandA(0, MCI_OPEN, MCI_OPEN_ELEMENT, (DWORD) &open)) {
        g_videoDevice = open.wDeviceID;

        MCI_GETDEVCAPS_PARMS caps;
        caps.dwItem = 0x4001;
        mciSendCommandA(g_videoDevice, MCI_GETDEVCAPS, MCI_GETDEVCAPS_ITEM | MCI_WAIT, (DWORD) &caps);

        DWORD playFlags = 0;
        if (p_flags & 0x20) {
            playFlags = MCI_DGV_PLAY_REPEAT;
        }
        if (p_flags & 1) {
            playFlags |= 0x2000000; // full screen
        } else {
            MCI_DGV_WINDOW_PARMSA window;
            window.hWnd = p_window;
            mciSendCommandA(g_videoDevice, MCI_WINDOW, MCI_DGV_WINDOW_HWND | MCI_WAIT, (DWORD) &window);

            RECT client;
            GetClientRect(p_window, &client);
            MCI_DGV_RECT_PARMS source;
            mciSendCommandA(g_videoDevice, MCI_WHERE, MCI_DGV_WHERE_SOURCE | MCI_WAIT, (DWORD) &source);

            MCI_DGV_RECT_PARMS dest;
            if (p_flags & 8) {
                int width = (source.rc.right - source.rc.left) * 2;
                int height = (source.rc.bottom - source.rc.top) * 2;
                CenterVideo(&dest.rc, client, width, height);
            } else if (p_flags & 2) {
                if (p_flags & 4) {
                    int height = (client.right - client.left) * (source.rc.bottom - source.rc.top) /
                                 (source.rc.right - source.rc.left);
                    dest.rc.left = client.left;
                    dest.rc.right = client.right;
                    dest.rc.top = (client.bottom - client.top) / 2 - height / 2;
                    dest.rc.bottom = height;
                } else {
                    CopyRect(&dest.rc, &client);
                }
            } else {
                int width = source.rc.right - source.rc.left;
                int height = source.rc.bottom - source.rc.top;
                CenterVideo(&dest.rc, client, width, height);
            }
            mciSendCommandA(g_videoDevice, MCI_PUT, MCI_DGV_PUT_DESTINATION | MCI_DGV_RECT | MCI_WAIT,
                            (DWORD) &dest);
        }

        MCI_PLAY_PARMS play;
        play.dwCallback = (DWORD) p_window;
        if (!mciSendCommandA(g_videoDevice, MCI_PLAY, ((p_flags & 0x10) ? MCI_WAIT : MCI_NOTIFY) | playFlags, (DWORD) &play)) {
            if (p_timeout) {
                g_videoTimer = SetTimer(0, 0x2a, p_timeout, 0);
            }
            if (!(p_flags & 0x10)) {
                FlushInput();
                MSG message;
                while (GetMessageA(&message, 0, 0, 0)) {
                    if (!HandleVideoMessage(&message)) {
                        TranslateMessage(&message);
                        DispatchMessageA(&message);
                    }
                }
            }
            if (g_videoTimer) {
                KillTimer(0, g_videoTimer);
            }
        }
        close.dwCallback = 0;
        mciSendCommandA(g_videoDevice, MCI_CLOSE, MCI_WAIT, (DWORD) &close);
    }
    Unsubclass(p_window);
    SetClassLongA(p_window, GCL_HCURSOR, oldCursor);
    return g_videoResult;
}

// FUNCTION: RCRACERS 0x00404ec0
int __fastcall HandleVideoMessage(MSG* p_message)
{
    switch (p_message->message) {
    case WM_TIMER:
        if (p_message->wParam != g_videoTimer) {
            return 0;
        }
    case WM_CLOSE:
    case WM_CHAR:
    case WM_LBUTTONDOWN:
        g_videoResult = 1;
        PostQuitMessage(0);
        return 1;
    case MM_MCINOTIFY:
        g_videoResult = 0;
        PostQuitMessage(0);
        return 1;
    }
    return 0;
}

// FUNCTION: RCRACERS 0x00404f30
void PlayIntro()
{
    int music = g_musicTrack;
    StopMusicTrack();
    StopMusicSystem();
    HideForVideo(g_window);
    if (!ShowIntro() && !IsDemo()) {
        ShutdownSound();
        KillTimer(g_window, 1);
        PlayIntroVideo();
        SetTimer(g_window, 1, 1000, 0);
        InitSound();
    }
    RestoreAfterVideo(g_window);
    StartMusicSystem();
    PlayMusicTrack(music);
}

// FUNCTION: RCRACERS 0x00404fb0
int __fastcall HideForVideo(HWND p_window)
{
    g_wasVisible = IsWindowVisible(g_mainWin.m_window);
    if (g_wasVisible) {
        ShowWindow(g_mainWin.m_window, SW_HIDE);
    }
    g_mainWin.SetFlags(8);
    g_mainWin.SetWallpaper(0, 0);
    InvalidateRect(p_window, 0, TRUE);
    UpdateWindow(p_window);
    return 1;
}

// FUNCTION: RCRACERS 0x00405010
int __fastcall RestoreAfterVideo(HWND p_window)
{
    g_mainWin.SetWallpaper("wallpaper.tbb", 0);
    SetDisplayMode();
    ((TrackScreen*) &g_unk0x0046ff80)->Unk0x00409de0(g_mainWin.m_buffer->m_palette);
    if (g_wasVisible) {
        ShowWindow(g_mainWin.m_window, SW_SHOW);
    }
    InvalidateRect(p_window, 0, TRUE);
    UpdateWindow(p_window);
    SetCursor(g_cursor);
    ResetMouse();
    return 1;
}

// FUNCTION: RCRACERS 0x00405080
void PlayIntroVideo()
{
    char path[260];
    sprintf(path, "%s%s", g_cdPath, "Intro.avi");
    PlayVideoFile(path, 4);
}

// FUNCTION: RCRACERS 0x004050c0
bool __fastcall PlayVideoFile(const char* p_file, int p_flags)
{
    if (FileExists(p_file)) {
        return PlayVideo(g_instance, g_window, p_file, g_appName, g_videoCursor, p_flags, 0) != 0;
    }
    return false;
}
