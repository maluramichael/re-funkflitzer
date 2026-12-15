// the main menu and the menu bar that slides in over the game in a window of its own, names invented

#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>

#include "menus/screens.h"
#include "menus/settings.h"
#include "menus/widgets.h"
#include "shell/app.h"
#include "shell/controls.h"
#include "shell/library.h"
#include "shell/menulib.h"
#include "sim/race.h"
#include "sim/track.h"

// more of menus/results.cpp, not rebuilt yet
struct Unk0x010dac60 {
    void Unk0x00430350(int p_mode, int p_unk); // 0x430350, sets up and starts a race of that mode
};

extern Unk0x010dac60 g_unk0x010dac60; // 0x10dac60
extern Race g_race;                   // 0x10d1be0

void ShowAboutDialog();                                 // 0x401730
void PlayIntro();                                       // 0x404f30
void __fastcall ShowControlPrefs();                     // 0x42d7c0
void __fastcall SelectResolution(unsigned int p_id);    // 0x42b6d0, only acts on ids of resolutions
void OpenTuningDialog();                          // 0x412af0

extern char g_appName[];      // 0x46fb24
extern int g_fullWindow;      // 0x46fb18
extern const char* g_menuResource; // 0x46beb8
extern HCURSOR g_handCursor;  // 0x46ff3c

// GLOBAL: RCRACERS 0x0046ff54
int g_menuCommand; // the button of the main menu that runs its animation

// GLOBAL: RCRACERS 0x0046ff58
int g_menuTimeout; // frames until the demo starts

// GLOBAL: RCRACERS 0x0046ff5c
int g_menuPage;

// GLOBAL: RCRACERS 0x0046ff60
HWND g_menuBar;

// GLOBAL: RCRACERS 0x0046ff64
int g_menuBarHidden;

// GLOBAL: RCRACERS 0x0046ff68
DWORD g_nextMenuBarCheck;

// GLOBAL: RCRACERS 0x0046ff6c
DWORD g_menuBarShownTime;

int __fastcall OpenWebSite();                                          // 0x405180
void __fastcall ShowHelp(unsigned long p_context, int p_minimize);     // 0x4051c0
int __fastcall OnMenuButton(TBIButton* p_button, int p_event);         // 0x405350
int __fastcall OnMenuAnimation(TBIButton* p_button, int p_event);      // 0x4053b0
void __fastcall OnMenuCommand(int p_id);                      // 0x405900
void __fastcall UpdateMenuChecks(HWND p_window);                       // 0x405fc0
void ShowMenuBar();                                                    // 0x4055a0
LRESULT CALLBACK MenuBarProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x4057b0

// FUNCTION: RCRACERS 0x00405100
void __fastcall UpdateMenu(void* p_menu)
{
    for (TBHotspot* control = FindControls(g_controlList, (int) p_menu, 0); control; control = control->m_nextFound) {
        control->m_redraw = 1;
    }
}

// FUNCTION: RCRACERS 0x00405130
void __fastcall EnableButton(int p_id, unsigned char p_enable)
{
    if (p_enable) {
        ClearControlFlags(8, p_id, 0);
    } else {
        SetControlFlags(8, p_id, 0);
    }
}

// FUNCTION: RCRACERS 0x00405150
void __fastcall ShowButton(int p_id, unsigned char p_show)
{
    EnableButton(p_id, p_show);
    if (p_show) {
        ClearControlFlags(4, p_id, 0);
    } else {
        SetControlFlags(4, p_id, 0);
    }
}

// FUNCTION: RCRACERS 0x00405180
int __fastcall OpenWebSite()
{
    if ((int) ShellExecuteA(g_app.m_window, "open", g_prefs.m_webSite, 0, 0, SW_SHOWNORMAL) > 32) {
        ShowWindow(g_app.m_window, SW_MINIMIZE);
        return 1;
    }
    return 0;
}

// FUNCTION: RCRACERS 0x004051c0
void __fastcall ShowHelp(unsigned long p_context, int p_minimize)
{
    if (WinHelpA(g_app.m_window, "MGHelp.hlp", HELP_CONTEXT, p_context) && p_minimize) {
        ShowWindow(g_app.m_window, SW_MINIMIZE);
    }
}

// FUNCTION: RCRACERS 0x004051f0
void ResetMenuTimeout()
{
    g_menuTimeout = 90;
}

// FUNCTION: RCRACERS 0x00405200
void __fastcall SetupMainMenu(TBInterface* p_page)
{
    g_menuTimeout = 90;
    PlayMenuMusic();
    g_menuPage = p_page->m_unk0x04;
    g_menuCommand = 0;
    SetHandlers(0x83e, 0, OnMenuAnimation, OnMainMenu);
    SetHandlers(0x837, 0, OnMenuButton, OnMainMenu);
    SetHandlers(0x838, 0, OnMenuButton, OnMainMenu);
    SetHandlers(0x839, 0, OnMenuButton, OnMainMenu);
    SetHandlers(0x83a, 0, OnMenuButton, OnMainMenu);
    SetHandlers(0x83b, 0, OnMenuButton, OnMainMenu);
    SetHandlers(0x83c, 0, OnMenuButton, OnMainMenu);
    SetHandlers(0x83d, 0, OnMenuButton, OnMainMenu);
    SetControlFlags(4, 0x837, 0);
    SetControlFlags(4, 0x838, 0);
    SetControlFlags(4, 0x839, 0);
    SetControlFlags(4, 0x83a, 0);
    SetControlFlags(4, 0x83b, 0);
    SetControlFlags(4, 0x83c, 0);
    SetControlFlags(4, 0x83d, 0);
}

// FUNCTION: RCRACERS 0x00405350
int __fastcall OnMenuButton(TBIButton* p_button, int p_event)
{
    if (p_event & 1) {
        if ((p_button->m_flags & 4) == 4) {
            p_button->m_flags &= ~4;
            p_button->m_frame = p_button->m_firstFrame;
        } else {
            p_button->m_frame = p_button->m_firstFrame + 1;
        }
        if (g_unk0x010dbf50 & 6) {
            p_event |= 0x300;
        }
    } else {
        p_button->m_flags |= 4;
    }
    UpdateMenu((void*) g_menuPage);
    return p_event;
}

// FUNCTION: RCRACERS 0x004053b0
int __fastcall OnMenuAnimation(TBIButton* p_button, int p_event)
{
    if (g_menuCommand) {
        if (p_button->m_frame < p_button->m_frameCount + p_button->m_firstFrame - 1) {
            p_button->m_frame++;
            p_button->m_redraw++;
            return p_event;
        }
        switch (g_menuCommand) {
        case 0x837:
            g_unk0x010dac60.Unk0x00430350(0, 1);
            break;
        case 0x838:
            g_unk0x010dac60.Unk0x00430350(1, 1);
            break;
        case 0x839:
            g_unk0x010dac60.Unk0x00430350(2, 2);
            break;
        case 0x83a:
            ShowControlPrefs();
            break;
        case 0x83b:
            OpenWebSite();
            OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
            break;
        }
    }
    return p_event;
}

// FUNCTION: RCRACERS 0x00405470
int __fastcall OnMainMenu(int p_id, int p_value)
{
    switch (p_id) {
    case 0x83c:
    case -1:
        ShowExitDialog(0);
        break;
    case -2: {
        WINDOWPLACEMENT placement;
        placement.length = sizeof(placement);
        if (!GetWindowPlacement(g_window, &placement) || placement.showCmd == SW_SHOWMINIMIZED) {
            g_menuTimeout = 90;
            return p_value;
        }
        if (g_menuTimeout > 0 && --g_menuTimeout <= 0) {
            g_menuTimeout = 90;
            g_unk0x010dac60.Unk0x00430350(4, 0);
        }
        break;
    }
    case 0x837:
    case 0x838:
    case 0x839:
    case 0x83a:
    case 0x83b:
        g_menuCommand = p_id;
        break;
    case 0x83d:
        ShowHelp(2, 1);
        break;
    case 0x83e:
    case 0x83f:
    case 0x840:
        p_value &= ~0x100;
        break;
    }
    return p_value;
}

// FUNCTION: RCRACERS 0x00405570
void HideMenu()
{
    if (!g_menuBarHidden && g_menuBar) {
        ShowWindow(g_menuBar, SW_HIDE);
        g_menuBarHidden = 1;
    }
}

// FUNCTION: RCRACERS 0x004055a0
void ShowMenuBar()
{
    if (g_menuBarHidden && !IsIconic(g_window) && !g_app.m_frontWindow) {
        g_menuBarHidden = 0;
        ShowWindow(g_menuBar, SW_SHOWNORMAL);
    }
}

// FUNCTION: RCRACERS 0x004055e0
void UpdateMenuBar()
{
    if (g_app.m_frontWindow) {
        HideMenu();
        return;
    }
    if (!g_fullWindow) {
        ShowMenuBar();
        return;
    }
    DWORD now = timeGetTime();
    if (now > g_nextMenuBarCheck) {
        HCURSOR cursor = GetCursor();
        if (cursor && cursor != g_handCursor) {
            POINT point;
            GetCursorPos(&point);
            if (point.y <= GetSystemMetrics(SM_CYMENU) + GetSystemMetrics(SM_CYCAPTION)) {
                ShowMenuBar();
                g_menuBarShownTime = now;
                g_nextMenuBarCheck = now + 1000;
                return;
            }
            if (now > g_menuBarShownTime + 500) {
                HideMenu();
            }
        }
        g_nextMenuBarCheck = now + 1000;
    }
}

// FUNCTION: RCRACERS 0x004056a0
void RefreshMenu()
{
    WNDCLASSA windowClass;
    windowClass.style = CS_VREDRAW | CS_HREDRAW;
    windowClass.lpfnWndProc = MenuBarProc;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 4;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = LoadIconA(g_instance, "ApplicationIcon");
    windowClass.hCursor = LoadCursorA(g_instance, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH) GetStockObject(BLACK_BRUSH);
    windowClass.lpszMenuName = g_menuResource;
    windowClass.lpszClassName = "RCMENUBAR";
    if (RegisterClassA(&windowClass)) {
        g_menuBar = CreateWindowExA(
            0, "RCMENUBAR", g_appName, WS_POPUP | WS_CLIPCHILDREN | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
            -GetSystemMetrics(SM_CXFRAME), -GetSystemMetrics(SM_CYFRAME),
            GetSystemMetrics(SM_CXSCREEN) + GetSystemMetrics(SM_CXFRAME) * 2,
            (GetSystemMetrics(SM_CYFRAME) - GetSystemMetrics(SM_CYBORDER)) * 2 + GetSystemMetrics(SM_CYMENU) +
                GetSystemMetrics(SM_CYCAPTION),
            g_window, 0, g_instance, 0);
        HideMenu();
        UpdateWindow(g_menuBar);
    }
}

// FUNCTION: RCRACERS 0x004057b0
LRESULT CALLBACK MenuBarProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case WM_NCACTIVATE:
        if (!p_wParam) {
            return 1;
        }
        break;
    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
        if (hit == HTCAPTION) {
            hit = 0;
        }
        return hit;
    }
    case WM_DESTROY:
        g_menuBar = 0;
        break;
    case WM_COMMAND:
        OnMenuCommand(p_wParam);
        break;
    case WM_INITMENU:
        UpdateMenuChecks(p_window);
        break;
    case WM_SYSCOMMAND:
        if (p_wParam == SC_MINIMIZE) {
            HideMenu();
            UpdateWindow(g_window);
            SendMessageA(g_window, WM_SYSCOMMAND, SC_MINIMIZE, p_lParam);
            return 0;
        } else if (p_wParam == SC_CLOSE) {
            PostMessageA(g_window, WM_COMMAND, 0xd0, 0);
            return 0;
        } else if (p_wParam == SC_MOVE) {
            return 0;
        }
        break;
    }
    return DefWindowProcA(p_window, p_message, p_wParam, p_lParam);
}

// FUNCTION: RCRACERS 0x00405900
void __fastcall OnMenuCommand(int p_id)
{
    g_race.IsRunning();
    switch (p_id & 0xffff) {
    case 0x1f6:
        ShowAboutDialog();
        break;
    case 0xd0:
        PostMessageA(g_window, WM_CLOSE, 0, 0);
        break;
    case 0xcf:
        g_race.Finish(0);
        break;
    case 0x9c41:
        g_prefs.m_musicVolume = g_prefs.m_musicVolume ? 0 : 30;
        ApplyCurrentSettings();
        break;
    case 0x9c4c:
        g_prefs.m_soundVolume = g_prefs.m_soundVolume ? 0 : 100;
        ApplyCurrentSettings();
        break;
    case 0x9c42:
    case 0x9c43:
    case 0x9c44:
    case 0x9c45:
    case 0x9c46:
    case 0x9c47:
    case 0x9c48:
    case 0x9c49:
    case 0x9c4a:
    case 0x9c4b:
        g_prefs.m_musicVolume = (p_id - 0x9c41) * 10;
        ApplyCurrentSettings();
        break;
    case 0x9c4d:
    case 0x9c4e:
    case 0x9c4f:
    case 0x9c50:
    case 0x9c51:
    case 0x9c52:
    case 0x9c53:
    case 0x9c54:
    case 0x9c55:
    case 0x9c56:
        g_prefs.m_soundVolume = (p_id - 0x9c4c) * 10;
        ApplyCurrentSettings();
        break;
    case 0x9c75:
        g_prefs.m_computerOpponents = 2;
        break;
    case 0x9c72:
        g_prefs.m_computerOpponents = 3;
        break;
    case 0x9c58:
        g_prefs.m_ambient = !g_prefs.m_ambient;
        ApplyCurrentSettings();
        break;
    case 0x9c62:
    case 0x9c63:
    case 0x9c64:
    case 0x9c65:
    case 0x9c66:
    case 0x9c67:
    case 0x9c68:
    case 0x9c69:
    case 0x9c6a:
    case 0x9c6b:
        g_prefs.m_gamma = (p_id - 0x9c61) * 10;
        ApplyCurrentSettings();
        g_track.Refresh();
        break;
    case 0x9c71:
        PlayIntro();
        break;
    case 0x9c77:
        g_prefs.m_computerOpponents = 1;
        break;
    case 0x9c87:
        g_prefs.m_powerUps = !g_prefs.m_powerUps;
        break;
    case 0x9c9b:
        g_prefs.m_raceType = 0;
        break;
    case 0x9c9c:
        g_prefs.m_raceType = 1;
        break;
    case 0x9c96:
        g_prefs.m_raceLength = 1;
        break;
    case 0x9c97:
        g_prefs.m_raceLength = 2;
        break;
    case 0x9c98:
        g_prefs.m_raceLength = 3;
        break;
    case 0x9c9d:
        g_prefs.m_computerVehicle = 0;
        break;
    case 0x9c9e:
        g_prefs.m_computerVehicle = 1;
        break;
    case 0x9c8e:
        g_prefs.m_computerOpponents = 0;
        break;
    case 0x9c8f:
        g_prefs.m_computerOpponentsM = !g_prefs.m_computerOpponentsM;
        break;
    case 0x9c8c:
        g_race.Finish(2);
        break;
    case 0x9c8b:
        g_race.Restart();
        break;
    case 0x9c9f:
        g_prefs.m_computerVehicle = 2;
        break;
    case 0x9ca4:
        g_prefs.m_raceLength = 4;
        break;
    case 0x9ca3:
        g_prefs.m_raceLength = 5;
        break;
    case 0x9ca5:
        g_prefs.m_raceLength = 6;
        break;
    case 0x9ca6:
        g_prefs.m_raceLength = 7;
        break;
    case 0x9ca7:
        g_prefs.m_raceLength = 8;
        break;
    case 0x9ca8:
        g_prefs.m_raceLength = 9;
        break;
    case 0x9ca9:
        g_prefs.m_raceLength = 10;
        break;
    case 0x9ca0:
        g_prefs.m_computerVehicle = 3;
        break;
    case 0x9ca1:
        g_prefs.m_computerVehicle = 4;
        break;
    case 0x9cb6:
        g_prefs.m_flipView = !g_prefs.m_flipView;
        break;
    case 0x9cb7:
        g_prefs.m_showNames = !g_prefs.m_showNames;
        break;
    case 0x9cb8:
        g_prefs.m_engineVolume = g_prefs.m_engineVolume ? 0 : 100;
        ApplyCurrentSettings();
        break;
    case 0x9cb9:
    case 0x9cba:
    case 0x9cbb:
    case 0x9cbc:
    case 0x9cbd:
    case 0x9cbe:
    case 0x9cbf:
    case 0x9cc0:
    case 0x9cc1:
    case 0x9cc2:
        g_prefs.m_engineVolume = (p_id - 0x9cb8) * 10;
        ApplyCurrentSettings();
        break;
    case 0x9cc3:
        g_prefs.m_announcerVolume = g_prefs.m_announcerVolume ? 0 : 100;
        ApplyCurrentSettings();
        break;
    case 0x9cc4:
    case 0x9cc5:
    case 0x9cc6:
    case 0x9cc7:
    case 0x9cc8:
    case 0x9cc9:
    case 0x9cca:
    case 0x9ccb:
    case 0x9ccc:
    case 0x9ccd:
        g_prefs.m_announcerVolume = (p_id - 0x9cc3) * 10;
        ApplyCurrentSettings();
        break;
    case 0x9caa:
        g_prefs.m_showNames = !g_prefs.m_showNames;
        break;
    case 0x9cab:
        g_prefs.m_showMap = !g_prefs.m_showMap;
        break;
    case 0x9cac:
        g_prefs.m_showVehicleInfo = !g_prefs.m_showVehicleInfo;
        break;
    case 0x9cb1:
        g_prefs.m_showPhysicsInfo = !g_prefs.m_showPhysicsInfo;
        break;
    case 0x9cad:
        g_prefs.m_showControlInfo = !g_prefs.m_showControlInfo;
        break;
    case 0x9cae:
        g_prefs.m_showCollisionInfo = !g_prefs.m_showCollisionInfo;
        break;
    case 0x9cb3:
        g_prefs.m_showBoundaryGrid = !g_prefs.m_showBoundaryGrid;
        break;
    case 0x9cb4:
        g_prefs.m_showHeightGrid = !g_prefs.m_showHeightGrid;
        break;
    case 0x9cb5:
        g_prefs.m_showTransponderGrid = !g_prefs.m_showTransponderGrid;
        break;
    case 0x9cb2:
        OpenTuningDialog();
        break;
    }
    SelectResolution(p_id);
}

// FUNCTION: RCRACERS 0x00405fc0
void __fastcall UpdateMenuChecks(HWND p_window)
{
    int running = g_race.IsRunning() && g_track.m_model;
    HMENU menu = GetMenu(p_window);
    CheckMenuItem(menu, 0x9c87, g_prefs.m_powerUps == 1 ? MF_CHECKED : MF_UNCHECKED);
    int direction = g_prefs.m_raceType;
    CheckMenuItem(menu, 0x9c9b, direction == 0 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c9c, direction == 1 ? MF_CHECKED : MF_UNCHECKED);
    int laps = g_prefs.m_raceLength;
    CheckMenuItem(menu, 0x9c96, laps == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c97, laps == 2 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c98, laps == 3 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca4, laps == 4 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca3, laps == 5 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca5, laps == 6 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca6, laps == 7 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca7, laps == 8 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca8, laps == 9 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca9, laps == 10 ? MF_CHECKED : MF_UNCHECKED);
    int vehicle = g_prefs.m_computerVehicle;
    CheckMenuItem(menu, 0x9c9d, vehicle == 0 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c9e, vehicle == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c9f, vehicle == 2 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca0, vehicle == 3 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9ca1, vehicle == 4 ? MF_CHECKED : MF_UNCHECKED);
    int opponents = g_prefs.m_computerOpponents;
    CheckMenuItem(menu, 0x9c8e, opponents == 0 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c77, opponents == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c75, opponents == 2 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c72, opponents == 3 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c8f, g_prefs.m_computerOpponentsM == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cb6, g_prefs.m_flipView == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9c58, g_prefs.m_ambient ? MF_CHECKED : MF_UNCHECKED);
    int percent;
    percent = g_prefs.m_gamma / 10;
    for (unsigned int gamma = 0; gamma < 10; gamma++) {
        CheckMenuItem(menu, 0x9c62 + gamma, percent == gamma + 1 ? MF_CHECKED : MF_UNCHECKED);
    }
    CheckMenuItem(menu, 0x9cb7, g_prefs.m_showNames ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cb8, g_prefs.m_engineVolume ? MF_CHECKED : MF_UNCHECKED);
    percent = g_prefs.m_engineVolume / 10;
    for (unsigned int engine = 0; engine < 10; engine++) {
        CheckMenuItem(menu, 0x9cb9 + engine, percent == engine + 1 ? MF_CHECKED : MF_UNCHECKED);
    }
    CheckMenuItem(menu, 0x9cc3, g_prefs.m_announcerVolume ? MF_CHECKED : MF_UNCHECKED);
    percent = g_prefs.m_announcerVolume / 10;
    for (unsigned int announcer = 0; announcer < 10; announcer++) {
        CheckMenuItem(menu, 0x9cc4 + announcer, percent == announcer + 1 ? MF_CHECKED : MF_UNCHECKED);
    }
    CheckMenuItem(menu, 0x9c4c, g_prefs.m_soundVolume ? MF_CHECKED : MF_UNCHECKED);
    percent = g_prefs.m_soundVolume / 10;
    for (unsigned int sound = 0; sound < 10; sound++) {
        CheckMenuItem(menu, 0x9c4d + sound, percent == sound + 1 ? MF_CHECKED : MF_UNCHECKED);
    }
    CheckMenuItem(menu, 0x9c41, g_prefs.m_musicVolume ? MF_CHECKED : MF_UNCHECKED);
    percent = g_prefs.m_musicVolume / 10;
    for (unsigned int music = 0; music < 10; music++) {
        CheckMenuItem(menu, 0x9c42 + music, percent == music + 1 ? MF_CHECKED : MF_UNCHECKED);
    }
    EnableMenuItem(menu, 0x9c8c, !running);
    EnableMenuItem(menu, 0x9c8b, !running);
    EnableMenuItem(menu, 0xcf, !running);
    g_prefs.m_resolution = ApplyResolution(g_prefs.m_resolution);
    CheckMenuItem(menu, 0x9caa, g_prefs.m_showNames == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cab, g_prefs.m_showMap == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cac, g_prefs.m_showVehicleInfo == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cb1, g_prefs.m_showPhysicsInfo == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cad, g_prefs.m_showControlInfo == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cae, g_prefs.m_showCollisionInfo == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cb3, g_prefs.m_showBoundaryGrid == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cb4, g_prefs.m_showHeightGrid == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 0x9cb5, g_prefs.m_showTransponderGrid == 1 ? MF_CHECKED : MF_UNCHECKED);
}

// FUNCTION: RCRACERS 0x00406510
void FreeGui()
{
    if (g_menuBar) {
        DestroyWindow(g_menuBar);
        g_menuBar = 0;
    }
}
