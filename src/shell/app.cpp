// APP.CPP of tbShell: start, settings and end of the program

#define TBPALETTE_DESTRUCTOR // the palette of ShutdownApp, see chaos/graph/palette.h
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "chaos/common.h"
#include "chaos/graph/bmsave.h"
#include "chaos/graph/font.h"
#include "chaos/graph/palette.h"
#include "chaos/graph/surface.h"
#include "chaos/input/gameinput.h"
#include "chaos/io/file.h"
#include "chaos/io/inifile.h"
#include "chaos/io/resource.h"
#include "chaos/misc/random.h"
#include "menus/tracklist.h"
#include "sim/race.h"
#include "sim/sounds.h"
#include "sim/track.h"
#include "sim/view.h"
#include "util/string.h"
#include "shell/app.h"
#include "shell/menulib.h"
#include "menus/settings.h"

extern int g_engineVolume; // 0x10da938, the start of the settings
extern unsigned int g_unk0x010dac28; // physical memory
extern int g_unk0x010dac2c;          // a fast processor

extern int g_pressedKey; // 0x10dbf74
extern Race g_race;
#include "shell/controls.h"
#include "shell/library.h"

class Timer {
public:
    void Start(); // 0x44e010

    DWORD m_start; // 0x00
};

struct ModelData;
void DoNothing(ModelData* p_model); // 0x4156b0, shared by all empty functions

struct ModelData;
void DoNothing(ModelData* p_model); // 0x4156b0, shared by all empty functions

// GLOBAL: RCRACERS 0x00468d9c
const char* g_resourceNames[9] = {"", "Data\\", "MAIN.RBX"};

extern const char* g_dataPaths[9]; // 0x468dc4

// GLOBAL: RCRACERS 0x0046beb4
const char* g_acceleratorResource = "ProgramMenu";

// GLOBAL: RCRACERS 0x0046beb8
const char* g_menuResource = "ProgramMenu";

// GLOBAL: RCRACERS 0x0046bebc
const char* g_iconResource = "ApplicationIcon";

// GLOBAL: RCRACERS 0x0046bec0
const char* g_childIconResource = "ChildIcon";

// GLOBAL: RCRACERS 0x0046fa00
char g_cdDataPath[260];

// GLOBAL: RCRACERS 0x0046fb04
int g_playerCount;

// GLOBAL: RCRACERS 0x0046fb08
Application g_app;

// GLOBAL: RCRACERS 0x0046fb18
int g_fullWindow;

// GLOBAL: RCRACERS 0x0046fb1c
int g_paint;

// GLOBAL: RCRACERS 0x0046fb20
int g_vehicleType;

// GLOBAL: RCRACERS 0x0046fb24
char g_appName[0x40];

// GLOBAL: RCRACERS 0x0046fb64
char g_repository[260];

// GLOBAL: RCRACERS 0x0046fc68
bool g_exitAfterRace;

// GLOBAL: RCRACERS 0x0046fc69
bool g_aiLearn;

// GLOBAL: RCRACERS 0x0046fc6a
bool g_aiOnly;

// GLOBAL: RCRACERS 0x0046fc6b
bool g_windowed;

// GLOBAL: RCRACERS 0x0046fc6c
int g_hasPalette;

// GLOBAL: RCRACERS 0x004686e8
int g_unk0x004686e8 = 1; // 0 once: the first menu needs no redraw

// GLOBAL: RCRACERS 0x0046fc70
DWORD g_nextMusicCheck;

// GLOBAL: RCRACERS 0x0046fc78
const char* g_dialogFile;

// GLOBAL: RCRACERS 0x0046fc7c
Dialog* g_menu;

// GLOBAL: RCRACERS 0x0046fc80
void(__fastcall* g_dialogSetup)(Dialog* p_dialog, const char* p_file);

// GLOBAL: RCRACERS 0x0046ff30
HCURSOR g_videoCursor;

// GLOBAL: RCRACERS 0x0046ff34
HCURSOR g_cursor;

extern HCURSOR g_waitCursor; // 0x46ff38

// GLOBAL: RCRACERS 0x0046ff3c
HCURSOR g_handCursor;

// GLOBAL: RCRACERS 0x0046ff70
Unk0x0046ff70 g_unk0x0046ff70;

// defined together and zeroed, so that they keep this order in memory
// GLOBAL: RCRACERS 0x0046fd00
char g_unk0x0046fd00[8] = {0}; // nothing refers to it

// GLOBAL: RCRACERS 0x0046fd08
char g_cdPath[260] = {0};

// GLOBAL: RCRACERS 0x0046fe0c
char g_gamePath[260] = {0}; // directory of the game

extern Font g_font;       // 0x46ff10
extern Font g_statusFont; // 0x46ff18
extern Font g_smallFont;  // 0x46ff20
extern Font g_nameFont;   // 0x46ff28
extern int g_unk0x004686e0; // 0x4686e0, menus/intro.cpp
extern IniFile g_gameIni;
extern Random g_effectRandom; // 0x10f4e94
extern int g_unk0x010da960;

// GLOBAL: RCRACERS 0x010dac30
int g_fastCd;

extern TrackList g_commandLineTracks; // 0x10dacc0, menus/tracklist.cpp

// GLOBAL: RCRACERS 0x010dca1c
char** g_arguments;

BOOL CALLBACK AppDialogProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);


// FUNCTION: RCRACERS 0x00401750
void __fastcall SaveScreenshot(const char* p_path)
{
    SaveBmp(p_path, (const PaletteImage*) g_mainWin.m_buffer);
}

// FUNCTION: RCRACERS 0x00401760
void Application::RedrawScreen()
{
    TBHotspot* control;
    if (g_dialog) {
        control = FindButton(0, g_dialog->m_page);
    } else {
        TBBuffer* buffer = g_mainWin.m_buffer;
        for (control = g_controlList; control; control = control->m_next) {
            if (control->m_surface == buffer && control->m_id != 0xfe63) {
                break;
            }
        }
    }
    if (control && control->m_onRelease) {
        control->m_onRelease(-2, 0);
    }
}

// FUNCTION: RCRACERS 0x004017b0
void Application::SetActive(unsigned char p_active)
{
    m_active = p_active;
    if (p_active) {
        StartMusicSystem();
    } else {
        StopMusicSystem();
    }
}

// FUNCTION: RCRACERS 0x004017e0
void Application::Idle()
{
    // the original passes the screen to the static method
    if (!((bool(__fastcall*)(Surface*)) Surface::IsDirectDraw)(&g_screen)) {
        g_mainWin.Update(0);
        HandleMenuKeys();
        UpdateDialogs(0);
    }
    if (g_unk0x010dbf64 || g_pressedKey) {
        g_cheats.Type(g_pressedKey);
        if (g_unk0x010dbf64 == 0x2c) {
            SaveScreenshot("snap.bmp");
        }
    }
    UpdateSound();
    if (m_active) {
        DWORD now = timeGetTime();
        if (now >= g_nextMusicCheck) {
            g_nextMusicCheck = now + 5000;
            UpdateMusic();
            TrackSoundList::RestartLoops();
        }
    }
}

// FUNCTION: RCRACERS 0x00401870
void CloseMainWindow()
{
    OpenMenu(0, 0, 0, 0);
    ShowWindow(g_mainWin.m_window, SW_HIDE);
    g_mainWin.SetMode(0);
    g_app.m_frontWindow = g_mainWin.m_window;
    HideMenu();
}

// FUNCTION: RCRACERS 0x004018b0
void ShowMenu()
{
    CloseViews();
    g_mainWin.SetWallpaper("wallpaper.tbb", 0);
    g_app.m_frontWindow = 0;
    ShowWindow(g_mainWin.m_window, SW_HIDE);
    g_mainWin.SetMode(1);
}

// FUNCTION: RCRACERS 0x004018f0
void Unk0x004018f0(const char* p_title)
{
    SetWindowTextA(g_app.m_frontWindow, p_title);
    BringWindowToTop(g_app.m_frontWindow);
}

// FUNCTION: RCRACERS 0x00401910
void SetDisplayPalette(tagPALETTEENTRY* p_palette, int p_first, int p_count)
{
    PALETTEENTRY entries[256];
    for (int i = 0; i < 256; i++) {
        entries[i].peRed = p_palette[i].peRed;
        entries[i].peGreen = p_palette[i].peGreen;
        entries[i].peBlue = p_palette[i].peBlue;
        entries[i].peFlags = 0;
    }
    TBPalette palette(0, 0);
    ((SystemPalette*) &palette)->LoadSystem();
    memcpy(&palette.m_colors[10 * sizeof(PALETTEENTRY)], &entries[10], 246 * sizeof(PALETTEENTRY));
    palette.Update();
    ((TrackScreen*) &g_unk0x0046ff80)->Unk0x00409de0(&palette);
}

// the original passes the track to RemoveSwapFile
inline void RemoveTrackSwapFile()
{
    ((void(__fastcall*)(Track*)) RemoveSwapFile)(&g_track);
}

// FUNCTION: RCRACERS 0x004019e0
void ShutdownApp()
{
    CloseViews();
    g_unk0x0046ff70.Shutdown();
    g_input.Close();
    g_views.Clear();
    g_screen.Shutdown();
    StopMusicSystem();
    ShutdownSound();
    g_font.Free();
    g_statusFont.Free();
    g_smallFont.Free();
    g_nameFont.Free();
    RemoveTrackSwapFile();
    SaveSettings((Settings*) &g_engineVolume);
    g_resources.Close();
    SetCursor(g_waitCursor);
    FreeToolTips();
    ApplyPalette(&TBPalette(0, 0), 1);
    DestroyControl(g_window);
    FreeGui();
}

// FUNCTION: RCRACERS 0x00401ae0
void SetDisplayMode()
{
    if (GetSystemMetrics(SM_CXSCREEN) <= 800) {
        g_mainWin.SetFlags(6);
        g_mainWin.SetWindowStyle(0);
        g_fullWindow = 1;
    } else {
        g_mainWin.SetFlags(2);
        g_mainWin.SetWindowStyle(0xcc0000);
        g_fullWindow = 0;
    }
}

inline int Limit(int p_value, int p_low, int p_high)
{
    if (p_value >= p_high) {
        return p_high;
    }
    if (p_value <= p_low) {
        return p_low;
    }
    return p_value;
}

// FUNCTION: RCRACERS 0x00401b40
bool Application::Init()
{
    if (!LoadProfileInt(0, "MultipleCopies", 0, 0) && IsAlreadyRunning("RCRacers")) {
        return false;
    }
    strcpy(g_appName, "Big Fun Funk-Flitzer");
    LoadVersion("RCRacers.tbv", 1);
    LoadVersion("music.tbv", 2);
    SetExitHandler(ShutdownApp);
    ParseCommandLine(g_arguments);
    if (!CheckMachine()) {
        return false;
    }
    LoadSettings((Settings*) &g_engineVolume);
    if (g_windowed) {
        g_unk0x010da960 = 0;
    }
    SetupWindow();
    InitPalette();

    g_app.m_instance = g_instance;
    g_app.m_window = g_window;
    g_app.m_active = 1;
    HDC dc = GetDC(g_window);
    if (dc) {
        int bits = GetDeviceCaps(dc, BITSPIXEL);
        g_hasPalette = GetDeviceCaps(dc, NUMCOLORS) != -1;
        ReleaseDC(g_app.m_window, dc);
        if (bits > 0 && bits < 8) {
            MessageBoxA(0, "Das Programm ben\xf6tigt mindestens 256 Farben.", 0, MB_ICONHAND);
            return false;
        }
    }
    if (GetSystemMetrics(SM_CXSCREEN) < 800) {
        MessageBoxA(0, "Das Programm ben\xf6tigt eine Bildschirmaufl\xf6sung von mindestens 800x600.", 0, MB_ICONHAND);
        return false;
    }

    g_videoCursor = LoadCursorA(g_app.m_instance, MAKEINTRESOURCE(0x66));
    g_cursor = LoadCursorA(g_app.m_instance, MAKEINTRESOURCE(0x67));
    g_waitCursor = LoadCursorA(g_app.m_instance, MAKEINTRESOURCE(0x68));
    g_handCursor = LoadCursorA(g_app.m_instance, MAKEINTRESOURCE(0x65));
    SetCursor(g_waitCursor);
    g_resources.Open(g_resourceNames, g_dataPaths);
    ((Timer*) &g_random)->Start(); // seeded with the time
    ((Timer*) &g_effectRandom)->Start();
    DoNothing((ModelData*) &g_screen);
    InitSound();
    StartMusicSystem();
    InitNetwork();
    g_input.Open();
    g_unk0x0046ff70.Init();
    g_vehicles.Init();
    InitProfiles();
    RemoveTrackSwapFile();
    if (!g_font.Load("font1.fnx") || !g_statusFont.Load("font2.fnx") || !g_smallFont.Load("font3.fnx") ||
        !g_nameFont.Load("font4.fnx")) {
        Assert("c:\\rcracing\\Dev\\tbShell\\APP.CPP", 600, "", 1);
    }
    InitToolTips();

    if (g_commandLineTracks.Has(0)) {
        g_track.SetInfo(g_commandLineTracks.Get(0));
        StartLoading();
        g_views.Clear();
        g_playerCount = Limit(g_playerCount, 1, 4);
        g_vehicleType = Limit(g_vehicleType, 1, 4);
        g_paint = Limit(g_paint, 1, 6);

        char names[4][16] = {"Homer", "ai_Marge", "ai_Bart", "ai_Lisa"};
        IniFile prefs("player");
        prefs.GetString("Prefs", "Player1Name", names[0], sizeof(names[0]), names[0]);
        prefs.GetString("Prefs", "Player2Name", names[1], sizeof(names[1]), names[1]);
        prefs.GetString("Prefs", "Player3Name", names[2], sizeof(names[2]), names[2]);
        prefs.GetString("Prefs", "Player4Name", names[3], sizeof(names[3]), names[3]);
        for (int i = 0; i < g_playerCount; i++) {
            View* view = g_views.Add(names[i], g_vehicleType, g_paint, 1);
            if (view && g_aiOnly) {
                view->m_flags |= 2;
            }
        }
        g_race.m_mode = 0;
        g_race.Start();
        return true;
    }

    PlayIntro();
    OpenMenu("MainMenu.tbi", OnMainMenu, (MenuSetup) SetupMainMenu, &g_unk0x0046ff80);
    return true;
}

// FUNCTION: RCRACERS 0x00402020
void __fastcall ParseCommandLine(char** p_args)
{
    GetModuleFileNameA(0, g_gamePath, sizeof(g_gamePath));
    char* slash = strrchr(g_gamePath, '\\');
    if (slash) {
        *slash = 0;
        if (g_gamePath[0] && g_gamePath[strlen(g_gamePath) - 1] != '\\') {
            strcat(g_gamePath, "\\");
        }
        SetCurrentDirectoryA(g_gamePath);
    }

    if (p_args) {
        for (int i = 0; p_args[i]; i++) {
            char* arg = p_args[i];
            if (*arg != '-') {
                g_commandLineTracks.Add(arg);
            } else if (!_strnicmp(arg, "-count:", 7)) {
                g_playerCount = atoi(arg + 7);
            } else if (!_strnicmp(arg, "-exit:", 6)) {
                g_exitAfterRace = atoi(arg + 6) != 0;
            } else if (!_strnicmp(arg, "-aionly:", 8)) {
                g_aiOnly = atoi(arg + 8) != 0;
            } else if (!_strnicmp(arg, "-ailearn:", 9)) {
                g_aiLearn = atoi(arg + 9) != 0;
            } else if (!_strnicmp(arg, "-window", 7)) {
                g_windowed = true;
            } else if (!_strnicmp(arg, "-paint:", 7)) {
                g_paint = atoi(arg + 7);
            } else if (!_strnicmp(arg, "-vehicle:", 9)) {
                arg += 9;
                if (!_strcmpi(arg, "buggy")) {
                    g_vehicleType = 1;
                } else if (!_strcmpi(arg, "stadium")) {
                    g_vehicleType = 2;
                } else if (!_strcmpi(arg, "monster")) {
                    g_vehicleType = 3;
                } else if (!_strcmpi(arg, "baja")) {
                    g_vehicleType = 4;
                }
            } else if (!_strnicmp(arg, "-repos:", 7)) {
                strncpy(g_repository, arg + 7, sizeof(g_repository));
            }
        }
    }

    if (g_repository[0]) {
        AddPath(g_resourceNames, g_repository);
        AddPath(g_dataPaths, g_repository);
    }

    HKEY key;
    if (!RegOpenKeyExA(HKEY_LOCAL_MACHINE, "Software\\Sierra On-Line\\RCRacers", 0, KEY_READ, &key)) {
        DWORD size = sizeof(g_cdPath);
        if (!RegQueryValueExA(key, "cddir", 0, 0, (BYTE*) g_cdPath, &size)) {
            if (g_cdPath[0] && g_cdPath[strlen(g_cdPath) - 1] != '\\') {
                strcat(g_cdPath, "\\");
            }
            strcat(g_cdPath, "RCRacers\\");
            sprintf(g_cdDataPath, "%s%s", g_cdPath, "DATA\\");
            AddPath(g_dataPaths, g_cdDataPath);
        }
        RegCloseKey(key);
    }
}

// FUNCTION: RCRACERS 0x004023e0
void __fastcall AddPath(const char** p_list, char* p_path)
{
    if (p_path && *p_path) {
        if (p_path[strlen(p_path) - 1] != '\\') {
            strcat(p_path, "\\");
        }
        for (int i = 0; i < 9; i++) {
            if (!p_list[i]) {
                p_list[i] = p_path;
                p_list[i + 1] = 0;
                return;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00402460
int CheckMachine()
{
    MEMORYSTATUS status;
    status.dwLength = sizeof(status);
    GlobalMemoryStatus(&status);
    g_unk0x010dac28 = status.dwTotalPhys;
    g_unk0x010dac2c = GetCpuType(0) >= 5;

    int speed = g_gameIni.GetInt("Prefs", "CDSpeed", 0);
    if (!speed) {
        speed = MeasureCdSpeed();
        g_gameIni.WriteInt("Prefs", "CDSpeed", speed);
    }
    g_fastCd = speed >= 4;

    if (g_unk0x010dac28 < 0x700000) {
        char text[0x50];
        char title[0x1e];
        LoadStringA(g_app.m_instance, 0xdb1, text, sizeof(text));
        LoadStringA(g_app.m_instance, 0xdb2, title, sizeof(title));
        MessageBoxA(0, text, title, MB_ICONHAND);
        return 0;
    }
    return 1;
}

// FUNCTION: RCRACERS 0x00402550
int MeasureCdSpeed()
{
    File file;
    char path[1000];
    sprintf(path, "%s%s", g_cdPath, "DATA\\BACKYARD.RBX");
    if (!file.Open(path, 0)) {
        return 2;
    }
    file.Read(path, sizeof(path));
    Sleep(100);
    DWORD start = GetTickCount();
    for (int i = 0; i < 1000; i++) {
        file.Read(path, sizeof(path));
    }
    int time = GetTickCount() - start;
    file.Close();
    if (time < 1000) {
        return 6;
    }
    return 1000000 / (time / 1000) / 1024 / 150;
}

// FUNCTION: RCRACERS 0x004026e0
void SetupWindow()
{
    g_menuResource = "APPMENU";
    g_acceleratorResource = 0;
    g_iconResource = "ApplicationIcon";
    g_childIconResource = "ChildIcon";
    g_mainWin.SetTitle(g_appName);
    g_mainWin.SetWallpaper("wallpaper.tbb", 0);
    SetDisplayMode();
    g_mainWin.SetStyle(0x400000);
    g_mainWin.SetMode(1);
    g_mainWin.SetColorDepth(8);
    g_mainWin.Open(0);
    RefreshMenu();
}

// FUNCTION: RCRACERS 0x00402770
void RunApp()
{
    if (!g_app.Init()) {
        ExitWithoutStart();
    }
    while (((TrackScreen*) &g_unk0x0046ff80)->Unk0x00409be0()) {
    }
}

// only the destructor of shell/proginterface.h
class ProgInterface {
public:
    ~ProgInterface(); // 0x4095f0
};

// FUNCTION: RCRACERS 0x004027a0
void __fastcall OpenMenu(const char* p_file, MenuHandler p_handler, MenuSetup p_setup, Unk0x0046ff80* p_window)
{
    if (g_menu) {
        // the original keeps the address for the second step
        void* memory = g_menu;
        ((ProgInterface*) g_menu)->~ProgInterface();
        operator delete(memory);
        g_menu = 0;
    }
    if (p_file && (g_menu = (Dialog*) LoadInterface(p_file, 2, (ReleaseHandler) p_handler)) != 0) {
        if (p_window) {
            char path[300];
            CopyString(path, GetFileName(p_file));
            CopyString(FindLast(path, '.'), ".pal");
            ((TrackScreen*) p_window)->Unk0x00409de0(&TBPalette(path, 0));
        }
        if (p_setup) {
            ((void(__fastcall*)(Dialog*, const char*)) p_setup)(g_menu, p_file);
        }
        if (g_unk0x004686e8) {
            if (g_hasPalette) {
                ShowWindow(g_mainWin.m_window, SW_HIDE);
                UpdateWindow(g_window);
            }
        } else {
            g_unk0x004686e8 = 1;
        }
        g_mainWin.SetFixedSize(((MenuInterface*) g_menu)->m_width, ((MenuInterface*) g_menu)->m_height);
        PressControl(0, 0);
        ShowWindow(g_mainWin.m_window, SW_SHOW);

        TBHotspot* control = FindControls(g_controlList, g_menu->m_page, 0);
        while (control && control->m_type != 4 && control->m_type != 0x41) {
            control = control->m_nextFound;
        }
        if (control) {
            ShowControl(control->m_id, 0);
        } else {
            ShowControl(0x10, 0);
        }
        ResetMouse();
    }
}

// FUNCTION: RCRACERS 0x00402960
void __fastcall OpenDialog(const char* p_file, MenuHandler p_handler, MenuSetup p_setup, Unk0x0046ff80* p_window)
{
    Dialog* dialog = (Dialog*) LoadInterface(p_file, 3, (ReleaseHandler) p_handler);
    if (dialog) {
        bool visible = IsWindowVisible(g_mainWin.m_window) != 0;
        if (g_hasPalette && visible) {
            ShowWindow(g_mainWin.m_window, SW_HIDE);
            InvalidateRect(g_window, 0, TRUE);
            UpdateWindow(g_window);
        }

        char path[300];
        CopyString(path, GetFileName(p_file));
        CopyString(FindLast(path, '.'), ".pal");
        ((MenuDialogContent*) dialog->m_content)->SetPalette(&TBPalette(path, 0));

        g_dialogFile = p_file;
        g_dialogSetup = (void(__fastcall*)(Dialog*, const char*)) p_setup;
        AddAtomA("pInterface");
        RunDialog(dialog, AppDialogProc, g_unk0x004686e0, -7777, -7777);
        g_dialogSetup = 0;
        g_dialogFile = 0;

        if (g_hasPalette && visible) {
            ShowWindow(g_mainWin.m_window, SW_SHOW);
            InvalidateRect(g_window, 0, TRUE);
            UpdateWindow(g_window);
        }
    }
}

// FUNCTION: RCRACERS 0x00402af0
BOOL CALLBACK AppDialogProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    ATOM atom = FindAtomA("pInterface");
    Dialog* dialog = (Dialog*) GetPropA(p_window, (LPCSTR) atom);

    switch (p_message) {
    case WM_INITDIALOG: {
        ShowWindow(p_window, SW_HIDE);
        dialog = g_dialog;
        SetPropA(p_window, (LPCSTR) atom, dialog);
        int result = LibraryDialogProc(p_window, WM_INITDIALOG, p_wParam, p_lParam);
        if (g_dialogSetup) {
            g_dialogSetup(dialog, g_dialogFile);
        }
        TBHotspot* control = FindControls(g_controlList, dialog->m_page, 0x10);
        if (control) {
            ShowControl(control->m_id, 0);
        }
        ResetMouse();
        PressControl(0, dialog->m_page);
        dialog->m_content->Unk0x10(0);
        ShowWindow(p_window, SW_SHOWNORMAL);
        RedrawWindow(p_window, 0, 0, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW | RDW_FRAME);
        return result;
    }
    case WM_CLOSE:
        EndDialog(p_window, p_wParam);
        break;
    case WM_DESTROY:
        if (dialog) {
            delete (ProgInterface*) dialog;
            SetPropA(p_window, (LPCSTR) atom, 0);
        }
        break;
    }
    return LibraryDialogProc(p_window, p_message, p_wParam, p_lParam);
}

// FUNCTION: RCRACERS 0x00402c20
void CloseDialog()
{
    if (g_dialog) {
        TBHotspot* control = FindButton(0, g_dialog->m_page);
        if (control) {
            EndDialog(((TBWinBuffer*) control->m_surface)->m_window, 0);
        }
    }
}

// Lies with cgraph.cpp in the original; the program closes the screen through this.
// FUNCTION: RCRACERS 0x0044c030
void Surface::Shutdown()
{
    Close();
}
