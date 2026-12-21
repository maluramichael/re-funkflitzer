// funkflitzer-launcher.exe: the start window. The player ticks boxes instead of typing switches.
//   funkflitzer-launcher.exe [-game <dir>] [-background] [-quit <s>] [-play] [-shot <file.bmp>] [-tab <n>]
// Tabs: Game (game folder, save folder, intro), Graphics, Sound, Developer. Play starts funkflitzer.exe -menu from the
// folder of the launcher. The settings of the engine (core/settings.h) go to funkflitzer.ini through the engine's own
// load_settings and save_settings; the launcher-only values go to [launcher] of the same file (launcher_options.h).
// "Copy music from CD" (Sound) writes the audio tracks of the game CD into music/ of the game folder, from a drive
// or a .cue image (audio/cd_import.h), in a thread of its own.
// Test switches: -background (window created off all screens, never in front, no ini read or written, the engine runs
// in background mode too), -quit <s> (close after s seconds), -play (start at once, wait for the engine and close with
// its exit code), -shot <file.bmp> (picture of the window, then close), -tab <n> (first tab to show, 0 to 3).
// Exit codes: 0 ok, 1 error.
#include <windows.h>

#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cwchar>
#include <initializer_list>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#include "core/background.h"
#include "core/settings.h"
#include "gfx/image.h"
#include "launcher_options.h"
#include "launcher_resource.h"
#include "platform/cd_drive.h"
#include "re/background.h"
#include "re/log.h"

using namespace funk;
using namespace funk::launcher;

namespace {

constexpr UINT_PTR kQuitTimer = 1;
constexpr UINT_PTR kShotTimer = 2;
constexpr UINT kCopyTrack = WM_APP + 1;  // wParam: the track the copy thread works on
constexpr UINT kCopyDone = WM_APP + 2;
constexpr int kVolumes = 4;
constexpr DWORD kEngineWaitMs = 60000;  // -play in background mode waits this long for the engine

// State of the dialog: from the command line, handed over in lParam and kept under DWLP_USER.
struct LauncherState {
    std::wstring game_arg;   // -game
    std::wstring shot_path;  // -shot
    double quit_after = -1;  // -quit <s>
    bool play_now = false;   // -play
    int tab = 0;             // -tab
    bool modeless = false;   // created as a modeless dialog in background mode
    int exit_code = 0;
    // the copy of the CD music
    std::thread copy;
    std::atomic<bool> stop_copy{false};
    funk::CdDriveImport copied;  // written by the thread, read after kCopyDone
    bool close_after_copy = false;
};

LauncherState& state_of(HWND dlg) {
    return *reinterpret_cast<LauncherState*>(GetWindowLongPtrW(dlg, DWLP_USER));
}

// EndDialog works for modal dialogs only; the modeless one is destroyed and ends the message loop.
void close_dialog(HWND dlg) {
    if (!state_of(dlg).modeless) {
        EndDialog(dlg, 0);
        return;
    }
    DestroyWindow(dlg);
    PostQuitMessage(0);
}

std::wstring trimmed(const std::wstring& s) {
    const std::size_t b = s.find_first_not_of(L" \t\r\n");
    return b == std::wstring::npos ? L"" : s.substr(b, s.find_last_not_of(L" \t\r\n") - b + 1);
}

std::wstring dialog_text(HWND dlg, int id) {
    std::wstring s(static_cast<std::size_t>(GetWindowTextLengthW(GetDlgItem(dlg, id))) + 1, L'\0');
    s.resize(static_cast<std::size_t>(GetDlgItemTextW(dlg, id, &s[0], static_cast<int>(s.size()))));
    return trimmed(s);
}

// The engine and its ini speak the ANSI code page (main.cpp: narrow, exe_dir).
std::string narrow(const std::wstring& s) {
    const int n = WideCharToMultiByte(CP_ACP, 0, s.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string out(n > 0 ? static_cast<std::size_t>(n - 1) : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_ACP, 0, s.c_str(), -1, &out[0], n, nullptr, nullptr);
    return out;
}

std::wstring exe_dir() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const std::wstring path = exe;
    return path.substr(0, path.find_last_of(L"\\/") + 1);
}

std::wstring ini_path() {
    return exe_dir() + L"funkflitzer.ini";  // next to the exe, where the engine reads it
}

bool exists(const std::wstring& path) {
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

std::wstring engine_path() {
    const std::wstring p = exe_dir() + L"funkflitzer.exe";
    return exists(p) ? p : L"";
}

// The game folder the engine will use: the chosen one, else its working directory (the folder of the exe).
std::wstring game_folder(HWND dlg) {
    const std::wstring dir = dialog_text(dlg, IDC_GAME);
    return dir.empty() ? exe_dir() : dir;
}

bool checked(HWND dlg, int id) {
    return IsDlgButtonChecked(dlg, id) == BST_CHECKED;
}

void check(HWND dlg, int id, bool on) {
    CheckDlgButton(dlg, id, on ? BST_CHECKED : BST_UNCHECKED);
}

int selected(HWND dlg, int id) {
    const LRESULT i = SendDlgItemMessageW(dlg, id, CB_GETCURSEL, 0, 0);
    return i == CB_ERR ? 0 : static_cast<int>(i);
}

void fill_combo(HWND dlg, int id, std::initializer_list<const wchar_t*> items, int current) {
    for (const wchar_t* item : items) SendDlgItemMessageW(dlg, id, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
    SendDlgItemMessageW(dlg, id, CB_SETCURSEL, static_cast<WPARAM>(current), 0);
}

// Renderer names as the ini and -renderer know them, in the order of the list.
constexpr const char* kRenderers[] = {"auto", "d3d9", "gdi"};

int renderer_index(const std::string& name) {
    for (int i = 0; i < static_cast<int>(std::size(kRenderers)); ++i)
        if (name == kRenderers[i]) return i;
    return 0;
}

// The sizes of the display modes, each once, smallest first, as "1920x1080".
void fill_sizes(HWND dlg) {
    std::vector<std::pair<int, int>> sizes;
    DEVMODEW mode = {};
    mode.dmSize = sizeof(mode);
    for (DWORD i = 0; EnumDisplaySettingsW(nullptr, i, &mode); ++i) {
        const int w = static_cast<int>(mode.dmPelsWidth), h = static_cast<int>(mode.dmPelsHeight);
        if (w >= 640 && h >= 480) sizes.emplace_back(w, h);
    }
    std::sort(sizes.begin(), sizes.end());
    sizes.erase(std::unique(sizes.begin(), sizes.end()), sizes.end());
    for (const auto& s : sizes) {
        const std::wstring text = format_size(s.first, s.second);
        SendDlgItemMessageW(dlg, IDC_WINDOW_SIZE, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }
}

// The four volumes in the order of the sliders.
int* volume_of(SoundSettings& s, int i) {
    int* const all[kVolumes] = {&s.sound, &s.engine, &s.announcer, &s.music};
    return all[i];
}

void show_volume(HWND dlg, int i) {
    const LRESULT v = SendDlgItemMessageW(dlg, IDC_VOLUME + i, TBM_GETPOS, 0, 0);
    SetDlgItemTextW(dlg, IDC_V_VOLUME + i, (std::to_wstring(v) + L" %").c_str());
}

// Controls to values. false with the reason in `error` when a field holds no usable value.
bool read_controls(HWND dlg, Settings& st, Options& o, std::wstring& error) {
    st.skip_intro = checked(dlg, IDC_SKIP);
    st.original = checked(dlg, IDC_ORIGINAL);
    DisplaySettings& d = st.display;
    d.mode = selected(dlg, IDC_MODE) == 1 ? WindowMode::Borderless : WindowMode::Windowed;
    d.renderer = kRenderers[std::clamp(selected(dlg, IDC_RENDERER), 0, 2)];
    d.vsync = checked(dlg, IDC_VSYNC);
    d.blur_borders = selected(dlg, IDC_BORDERS) == 0;
    if (!parse_size(dialog_text(dlg, IDC_WINDOW_SIZE), d.width, d.height)) {
        error = L"The window size wants <width>x<height>, each from 320 to 16384.";
        return false;
    }
    if (!parse_zoom(dialog_text(dlg, IDC_ZOOM), d.zoom)) {
        error = L"The zoom wants a number from 0.25 to 8.";
        return false;
    }
    for (int i = 0; i < kVolumes; ++i)
        *volume_of(st.sound, i) = static_cast<int>(SendDlgItemMessageW(dlg, IDC_VOLUME + i, TBM_GETPOS, 0, 0));
    o.game_dir = dialog_text(dlg, IDC_GAME);
    o.save_dir = dialog_text(dlg, IDC_SAVE);
    o.autopilot = checked(dlg, IDC_AUTOPILOT);
    o.record = dialog_text(dlg, IDC_RECORD);
    o.laps = dialog_text(dlg, IDC_LAPS);
    o.seed = dialog_text(dlg, IDC_SEED);
    o.cup = checked(dlg, IDC_CUP);
    o.record_music = checked(dlg, IDC_RECORD_MUSIC);
    o.shot = dialog_text(dlg, IDC_SHOT);
    o.quit = checked(dlg, IDC_QUIT);
    o.background = checked(dlg, IDC_BACKGROUND);
    error = validate(o);
    return error.empty();
}

// Values to controls: the ini first, then the command line over it. Background mode starts from the defaults.
void fill_controls(HWND dlg, const LauncherState& ls) {
    const bool unattended = background_mode();
    Settings st = unattended ? Settings{} : load_settings(narrow(ini_path()));
    Options o = unattended ? Options{} : load_options(ini_path());
    if (!ls.game_arg.empty()) o.game_dir = ls.game_arg;
    SetDlgItemTextW(dlg, IDC_GAME, o.game_dir.c_str());
    SetDlgItemTextW(dlg, IDC_SAVE, o.save_dir.c_str());
    check(dlg, IDC_SKIP, st.skip_intro);
    check(dlg, IDC_ORIGINAL, st.original);
    const DisplaySettings& d = st.display;
    fill_combo(dlg, IDC_MODE, {L"Windowed", L"Borderless fullscreen"}, d.mode == WindowMode::Borderless ? 1 : 0);
    fill_sizes(dlg);
    SetDlgItemTextW(dlg, IDC_WINDOW_SIZE, format_size(d.width, d.height).c_str());
    fill_combo(dlg, IDC_RENDERER, {L"Automatic", L"Direct3D 9", L"GDI (software)"}, renderer_index(d.renderer));
    check(dlg, IDC_VSYNC, d.vsync);
    fill_combo(dlg, IDC_BORDERS, {L"Blurred picture", L"Black"}, d.blur_borders ? 0 : 1);
    for (const wchar_t* zoom : {L"0.5", L"0.75", L"1", L"1.25", L"1.5", L"2", L"3", L"4"})
        SendDlgItemMessageW(dlg, IDC_ZOOM, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(zoom));
    SetDlgItemTextW(dlg, IDC_ZOOM, format_zoom(d.zoom).c_str());
    for (int i = 0; i < kVolumes; ++i) {
        SendDlgItemMessageW(dlg, IDC_VOLUME + i, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        SendDlgItemMessageW(dlg, IDC_VOLUME + i, TBM_SETTICFREQ, 10, 0);
        SendDlgItemMessageW(dlg, IDC_VOLUME + i, TBM_SETPAGESIZE, 0, 10);
        SendDlgItemMessageW(dlg, IDC_VOLUME + i, TBM_SETPOS, TRUE, *volume_of(st.sound, i));
        show_volume(dlg, i);
    }
    SetDlgItemTextW(dlg, IDC_LAPS, o.laps.c_str());
    SetDlgItemTextW(dlg, IDC_SEED, o.seed.c_str());
    check(dlg, IDC_CUP, o.cup);
    check(dlg, IDC_RECORD_MUSIC, o.record_music);
}

// Tabs and their controls: show_page shows the controls of the chosen tab only.
struct PageItem {
    int id;
    int page;
};
constexpr const wchar_t* kTabNames[] = {L"Game", L"Graphics", L"Sound", L"Developer"};
constexpr PageItem kPages[] = {
    {IDC_L_GAME, 0},      {IDC_GAME, 0},        {IDC_GAME_BROWSE, 0},  {IDC_L_SAVE, 0},   {IDC_SAVE, 0},
    {IDC_SAVE_BROWSE, 0}, {IDC_SKIP, 0},        {IDC_ORIGINAL, 0},     {IDC_L_MODE, 1},   {IDC_MODE, 1},
    {IDC_L_SIZE, 1},      {IDC_WINDOW_SIZE, 1}, {IDC_L_RENDERER, 1},   {IDC_RENDERER, 1}, {IDC_L_ZOOM, 1},
    {IDC_ZOOM, 1},        {IDC_L_BORDERS, 1},   {IDC_BORDERS, 1},      {IDC_VSYNC, 1},    {IDC_AUTOPILOT, 3},
    {IDC_L_RECORD, 3},    {IDC_RECORD, 3},      {IDC_L_LAPS, 3},       {IDC_LAPS, 3},     {IDC_L_SEED, 3},
    {IDC_SEED, 3},        {IDC_CUP, 3},         {IDC_RECORD_MUSIC, 3}, {IDC_L_SHOT, 3},   {IDC_SHOT, 3},
    {IDC_QUIT, 3},        {IDC_BACKGROUND, 3},  {IDC_L_NOTE, 3},       {IDC_MUSIC_CD, 2}, {IDC_L_MUSIC_CD, 2},
};

void show_page(HWND dlg, int page) {
    for (const PageItem& item : kPages) ShowWindow(GetDlgItem(dlg, item.id), item.page == page ? SW_SHOW : SW_HIDE);
    for (int i = 0; i < kVolumes; ++i)
        for (const int base : {IDC_VOLUME, IDC_L_VOLUME, IDC_V_VOLUME})
            ShowWindow(GetDlgItem(dlg, base + i), page == 2 ? SW_SHOW : SW_HIDE);
}

void select_page(HWND dlg, int page) {
    TabCtrl_SetCurSel(GetDlgItem(dlg, IDC_TABS), page);
    show_page(dlg, page);
}

// Laps, cup and music only count with a video; the others have no such link.
void refresh_developer(HWND dlg) {
    const BOOL video = !dialog_text(dlg, IDC_RECORD).empty();
    for (const int id : {IDC_L_LAPS, IDC_LAPS, IDC_CUP, IDC_RECORD_MUSIC}) EnableWindow(GetDlgItem(dlg, id), video);
}

// Does the folder hold the game, and is the engine next to the launcher? Play needs both.
void refresh(HWND dlg) {
    const bool game = exists(game_folder(dlg) + L"\\Data\\main.rbx");
    const bool engine = !engine_path().empty();
    std::wstring text = game ? L"Game data found." : L"No game data here: the folder must hold Data\\main.rbx.";
    if (!engine) text += L"\r\nfunkflitzer.exe is missing next to the launcher.";
    SetDlgItemTextW(dlg, IDC_STATUS, text.c_str());
    const bool copying = state_of(dlg).copy.joinable();
    EnableWindow(GetDlgItem(dlg, IDOK), game && engine && !copying);
    EnableWindow(GetDlgItem(dlg, IDC_MUSIC_CD), game || copying);  // while copying it stops
    refresh_developer(dlg);
}

void browse_folder(HWND dlg, int edit_id) {
    wchar_t name[MAX_PATH] = {};
    BROWSEINFOW info = {};
    info.hwndOwner = dlg;
    info.pszDisplayName = name;
    info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&info);
    if (!item) return;
    wchar_t path[MAX_PATH] = {};
    if (SHGetPathFromIDListW(item, path)) SetDlgItemTextW(dlg, edit_id, path);
    CoTaskMemFree(item);
}

// The engine's file first, then [launcher] into the same file; both keep the lines of the other. Not in background
// mode: a test run neither reads nor writes the ini.
void remember(const Settings& st, const Options& o) {
    if (background_mode()) return;
    if (!save_settings(narrow(ini_path()), st) || !save_options(ini_path(), o))
        re::log_line("cannot write %s", narrow(ini_path()).c_str());
}

// funkflitzer.exe with the switches of the dialog. In background mode (a test run) the engine runs in background mode
// too, closes at once, and the launcher waits for it and takes over its exit code.
bool play(HWND dlg) {
    Settings st;
    Options o;
    std::wstring error;
    if (!read_controls(dlg, st, o, error)) {
        SetDlgItemTextW(dlg, IDC_STATUS, error.c_str());
        return false;
    }
    const std::wstring exe = engine_path();
    if (exe.empty()) return false;
    if (!background_mode()) {
        remember(st, o);
    } else {
        o.background = true;
        o.quit = true;
    }
    const std::wstring line = command_line(exe, engine_args(o));
    re::log_line("start: %s", narrow(line).c_str());
    std::vector<wchar_t> buf(line.begin(), line.end());
    buf.push_back(0);
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(exe.c_str(), buf.data(), nullptr, nullptr, FALSE, 0, nullptr, exe_dir().c_str(), &si, &pi))
        return false;
    CloseHandle(pi.hThread);
    bool ok = true;
    if (background_mode()) {
        DWORD code = 1;
        ok = WaitForSingleObject(pi.hProcess, kEngineWaitMs) == WAIT_OBJECT_0 &&
             GetExitCodeProcess(pi.hProcess, &code) && code == 0;
        if (!ok) re::log_line("engine: no clean exit");
    }
    CloseHandle(pi.hProcess);
    return ok;
}

// Picture of the dialog as a BMP, also when it lies off all screens.
bool save_window_shot(HWND dlg, const std::wstring& path) {
    RECT r = {};
    GetWindowRect(dlg, &r);
    const int w = r.right - r.left, h = r.bottom - r.top;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;  // rows top to bottom
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP dib = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, screen);
    if (!dib) {
        DeleteDC(mem);
        return false;
    }
    HGDIOBJ old = SelectObject(mem, dib);
    constexpr UINT kRenderFullContent = 2;  // PW_RENDERFULLCONTENT, newer than the XP headers
    const bool drawn = PrintWindow(dlg, mem, kRenderFullContent) != FALSE;
    Image image(w, h);
    const std::uint32_t* src = static_cast<const std::uint32_t*>(bits);
    for (std::size_t i = 0; i < image.pixels.size(); ++i) image.pixels[i] = src[i] | 0xFF000000u;
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    return drawn && save_bmp(image, narrow(path));
}

// From the CD drive, or from `cue` if one is given. The dialog stays usable; the button stops the copy.
void start_copy(HWND dlg, const std::string& cue) {
    LauncherState& ls = state_of(dlg);
    const std::string game = narrow(game_folder(dlg));
    ls.stop_copy = false;
    ls.copy = std::thread([dlg, &ls, game, cue] {
        int last = 0;
        const auto progress = [dlg, &ls, &last](int track) {
            if (track != last) PostMessageW(dlg, kCopyTrack, static_cast<WPARAM>(last = track), 0);
            return !ls.stop_copy;
        };
        if (cue.empty()) {
            ls.copied = import_cd_drive(game, progress);
        } else {
            ls.copied = CdDriveImport{};
            static_cast<audio::CdImport&>(ls.copied) = audio::import_cue(cue, game, progress);
        }
        PostMessageW(dlg, kCopyDone, cue.empty() ? 1 : 0, 0);
    });
    SetDlgItemTextW(dlg, IDC_MUSIC_CD, L"Stop");
    refresh(dlg);  // greys Play
    SetDlgItemTextW(dlg, IDC_STATUS, L"Looking for the music...");
}

// The .cue of a CD image, "" if the player closes the window.
std::string choose_cue(HWND dlg) {
    wchar_t path[MAX_PATH] = {};
    OPENFILENAMEW open = {};
    open.lStructSize = sizeof(open);
    open.hwndOwner = dlg;
    open.lpstrFilter = L"CD image (*.cue)\0*.cue\0";
    open.lpstrFile = path;
    open.nMaxFile = MAX_PATH;
    open.lpstrTitle = L"No music CD in a drive. Choose the .cue of a CD image";
    open.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&open) ? narrow(path) : std::string();
}

void copy_done(HWND dlg, bool from_drive) {
    LauncherState& ls = state_of(dlg);
    ls.copy.join();
    SetDlgItemTextW(dlg, IDC_MUSIC_CD, L"Copy music from CD");
    refresh(dlg);
    const CdDriveImport& done = ls.copied;
    if (ls.close_after_copy) {
        close_dialog(dlg);
        return;
    }
    std::wstring text;
    if (from_drive && !done.drive && !background_mode()) {
        const std::string cue = choose_cue(dlg);
        if (!cue.empty()) {
            start_copy(dlg, cue);
            return;
        }
        text = L"No music copied.";
    } else if (!done.error.empty()) {
        text = L"Music: " + std::wstring(done.error.begin(), done.error.end()) + L".";
    } else {
        text = L"Music copied: " + std::to_wstring(done.written) + L" tracks, " + std::to_wstring(done.kept) +
               L" were there already.";
    }
    re::log_line("%s", narrow(text).c_str());
    SetDlgItemTextW(dlg, IDC_STATUS, text.c_str());
}

// The button: starts the copy, or stops the running one.
void on_music_button(HWND dlg) {
    LauncherState& ls = state_of(dlg);
    if (ls.copy.joinable())
        ls.stop_copy = true;
    else
        start_copy(dlg, "");
}

// Play, Exit and the close button. A running copy is stopped first and takes its half track with it.
bool wait_for_copy(HWND dlg) {
    LauncherState& ls = state_of(dlg);
    if (!ls.copy.joinable()) return false;
    ls.stop_copy = true;
    ls.close_after_copy = true;
    SetDlgItemTextW(dlg, IDC_STATUS, L"Stopping the copy...");
    return true;
}

// The dialogs get no class icon: set the one of the exe for the taskbar and Alt+Tab.
void set_app_icon(HWND dlg) {
    const HINSTANCE inst = GetModuleHandleW(nullptr);
    for (const int is_small : {0, 1}) {
        const int cx = GetSystemMetrics(is_small ? SM_CXSMICON : SM_CXICON),
                  cy = GetSystemMetrics(is_small ? SM_CYSMICON : SM_CYICON);
        SendMessageW(dlg, WM_SETICON, is_small ? ICON_SMALL : ICON_BIG,
                     reinterpret_cast<LPARAM>(LoadImageW(inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, cx, cy, 0)));
    }
}

INT_PTR init_dialog(HWND dlg, LauncherState& ls) {
    SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(&ls));
    set_app_icon(dlg);
    HWND tabs = GetDlgItem(dlg, IDC_TABS);
    for (int i = 0; i < static_cast<int>(std::size(kTabNames)); ++i) {
        TCITEMW item = {};
        item.mask = TCIF_TEXT;
        item.pszText = const_cast<LPWSTR>(kTabNames[i]);
        TabCtrl_InsertItem(tabs, i, &item);
    }
    fill_controls(dlg, ls);
    select_page(dlg, std::clamp(ls.tab, 0, static_cast<int>(std::size(kTabNames)) - 1));
    refresh(dlg);
    if (ls.quit_after >= 0) SetTimer(dlg, kQuitTimer, static_cast<UINT>(ls.quit_after * 1000), nullptr);
    if (!ls.shot_path.empty()) SetTimer(dlg, kShotTimer, 300, nullptr);  // after the first paint
    if (ls.play_now) {
        if (!play(dlg)) ls.exit_code = 1;
        close_dialog(dlg);
    }
    // FALSE: no focus; in background mode the dialog is shown without activation after it was created.
    return background_mode() ? FALSE : TRUE;
}

INT_PTR CALLBACK dialog_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {  // NOLINT(bugprone-switch-missing-default-case): the rest is FALSE
        case WM_INITDIALOG:
            return init_dialog(dlg, *reinterpret_cast<LauncherState*>(lp));
        case WM_TIMER:
            if (wp == kShotTimer) {
                KillTimer(dlg, kShotTimer);
                if (!save_window_shot(dlg, state_of(dlg).shot_path)) state_of(dlg).exit_code = 1;
                close_dialog(dlg);
            } else if (wp == kQuitTimer) {
                if (!wait_for_copy(dlg)) close_dialog(dlg);
            }
            return TRUE;
        case kCopyTrack:
            SetDlgItemTextW(dlg, IDC_STATUS, (L"Copying track " + std::to_wstring(wp) + L"...").c_str());
            return TRUE;
        case kCopyDone:
            copy_done(dlg, wp != 0);
            return TRUE;
        case WM_HSCROLL: {  // a slider moved
            const int id = GetDlgCtrlID(reinterpret_cast<HWND>(lp));
            if (id >= IDC_VOLUME && id < IDC_VOLUME + kVolumes) show_volume(dlg, id - IDC_VOLUME);
            return TRUE;
        }
        case WM_NOTIFY:
            if (reinterpret_cast<NMHDR*>(lp)->idFrom == IDC_TABS && reinterpret_cast<NMHDR*>(lp)->code == TCN_SELCHANGE)
                show_page(dlg, TabCtrl_GetCurSel(GetDlgItem(dlg, IDC_TABS)));
            return TRUE;
        case WM_COMMAND:
            switch (LOWORD(wp)) {  // NOLINT(bugprone-switch-missing-default-case): the rest is FALSE
                case IDC_GAME:
                case IDC_RECORD:
                    if (HIWORD(wp) == EN_CHANGE) refresh(dlg);
                    return TRUE;
                case IDC_GAME_BROWSE:
                    browse_folder(dlg, IDC_GAME);
                    return TRUE;
                case IDC_SAVE_BROWSE:
                    browse_folder(dlg, IDC_SAVE);
                    return TRUE;
                case IDC_MUSIC_CD:
                    on_music_button(dlg);
                    return TRUE;
                case IDOK:
                    if (!state_of(dlg).copy.joinable() && play(dlg)) close_dialog(dlg);
                    return TRUE;
                case IDCANCEL: {  // Exit keeps what was changed, when it is usable
                    Settings st;
                    Options o;
                    std::wstring error;
                    if (read_controls(dlg, st, o, error)) remember(st, o);
                    if (!wait_for_copy(dlg)) close_dialog(dlg);
                    return TRUE;
                }
            }
            break;
    }
    return FALSE;
}

void parse_args(LauncherState& ls) {
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return;
    for (int i = 1; i < argc; ++i) {
        const std::wstring a = argv[i];
        const bool has_value = i + 1 < argc;
        if (a == L"-game" && has_value) {
            ls.game_arg = trimmed(argv[++i]);
        } else if (a == L"-background") {
            _wputenv_s(L"FUNKFLITZER_BACKGROUND", L"1");  // the engine inherits it
        } else if (a == L"-play") {
            ls.play_now = true;
        } else if (a == L"-quit" && has_value) {
            ls.quit_after = std::wcstod(argv[++i], nullptr);
            _wputenv_s(L"FUNKFLITZER_BACKGROUND", L"1");
        } else if (a == L"-shot" && has_value) {
            ls.shot_path = argv[++i];
            _wputenv_s(L"FUNKFLITZER_BACKGROUND", L"1");
        } else if (a == L"-tab" && has_value) {
            ls.tab = static_cast<int>(std::wcstol(argv[++i], nullptr, 10));
        }
    }
    LocalFree(reinterpret_cast<HLOCAL>(argv));
}

}  // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int) {
    LauncherState ls;
    parse_args(ls);
    re::log_open(narrow(exe_dir() + L"funkflitzer-launcher.log"));
    INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_STANDARD_CLASSES | ICC_TAB_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&icc);
    CoInitialize(nullptr);  // for the folder dialog
    const LPARAM param = reinterpret_cast<LPARAM>(&ls);
    if (background_mode()) {
        ls.modeless = true;
        // Created invisible, then shown at the back, off all screens, without activation.
        HWND dlg = CreateDialogParamW(inst, MAKEINTRESOURCEW(IDD_LAUNCHER), nullptr, dialog_proc, param);
        if (!dlg) return ls.play_now ? ls.exit_code : 1;  // -play closes the dialog while it is created
        SetWindowPos(dlg, HWND_BOTTOM, re::kBackgroundPos, re::kBackgroundPos, 0, 0,
                     SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        MSG m;
        while (GetMessageW(&m, nullptr, 0, 0) > 0) {
            if (!IsDialogMessageW(dlg, &m)) {
                TranslateMessage(&m);
                DispatchMessageW(&m);
            }
        }
        CoUninitialize();
        return ls.exit_code;
    }
    DialogBoxParamW(inst, MAKEINTRESOURCEW(IDD_LAUNCHER), nullptr, dialog_proc, param);
    CoUninitialize();
    return ls.exit_code;
}
