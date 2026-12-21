// re-funkflitzer-setup.exe: installs re-funkflitzer for players without a build environment (docs/installer.md).
//   re-funkflitzer-setup.exe                          window: choose the game folder, Install, Uninstall
//   re-funkflitzer-setup.exe /S /game <dir> [/desktop] [/force]   install silently
//   re-funkflitzer-setup.exe /S /uninstall            uninstall silently
// Exit codes (silent): 0 ok, 1 error, 3 no game data in the folder. Code 2 (unknown version) never happens because no
// version is checked; /force is accepted and does nothing.
// Test switches: /testroot <dir> (program, Start menu, desktop and Apps entry go under <dir> and
// HKCU\Software\re-funkflitzer-test, nothing shows up for the user), -background, -shot <file.bmp>, -quit for the
// window. Log: %TEMP%\re-funkflitzer-setup.log.
// Installed per user, no admin rights: the engine writes funkflitzer.ini, funkflitzer.log and save\ next to itself,
// and the game folder (read only) may lie under Program Files.
#include <windows.h>

#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "game_check.h"
#include "launcher_options.h"
#include "re/background.h"
#include "resource.h"

#ifndef FUNKFLITZER_VERSION
#define FUNKFLITZER_VERSION "dev"
#endif

using namespace funk::setup;

namespace {

const wchar_t kTitle[] = L"re-funkflitzer Setup";
const wchar_t kAppsKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\re-funkflitzer";
const wchar_t kTestKey[] = L"Software\\re-funkflitzer-test";
const wchar_t kEngine[] = L"funkflitzer.exe";
const wchar_t kLauncher[] = L"funkflitzer-launcher.exe";
const wchar_t kSetup[] = L"re-funkflitzer-setup.exe";
const wchar_t kLink[] = L"re-funkflitzer.lnk";  // points to the launcher
// Files the engine and the launcher write next to themselves and the uninstall removes. funkflitzer.ini and save\ stay.
const wchar_t* const kLogs[] = {L"funkflitzer.log", L"funkflitzer-launcher.log"};
const wchar_t* const kLegal[] = {L"LICENSE.txt", L"NOTICE.txt"};  // IDR_LICENSE, IDR_NOTICE
constexpr UINT_PTR kShotTimer = 1;

// Every place the setup touches. The test layout moves all of them under one folder.
struct Layout {
    std::wstring install_dir, start_menu_dir, desktop_dir;
    std::wstring apps_key;        // under HKEY_CURRENT_USER
    std::wstring uninstall_args;  // appended to the uninstall commands (test run: the same /testroot)
};

struct Args {
    bool quiet = false, uninstall = false, desktop = false;
    std::wstring game, test_root, shot;
    bool quit = false;
};

Layout g_layout;
std::wstring g_game;  // /game, preset of the window
Args g_args;
bool g_uninstalled = false, g_failed = false;

bool background() {
    return re::background_mode("FUNKFLITZER_BACKGROUND");
}

std::wstring widen(const char* s) {
    std::wstring w;
    while (*s) w += wchar_t(static_cast<unsigned char>(*s++));
    return w;
}

void note(const std::wstring& line) {
    wchar_t tmp[MAX_PATH];
    if (!GetTempPathW(MAX_PATH, tmp)) return;
    FILE* f = _wfopen((std::wstring(tmp) + L"re-funkflitzer-setup.log").c_str(), L"a, ccs=UTF-8");
    if (!f) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fwprintf(f, L"%04u-%02u-%02u %02u:%02u:%02u %ls\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
             line.c_str());
    fclose(f);
}

std::wstring trimmed(std::wstring s) {
    while (!s.empty() && (s.back() == L' ' || s.back() == L'"')) s.pop_back();
    while (!s.empty() && (s.front() == L' ' || s.front() == L'"')) s.erase(0, 1);
    while (s.size() > 3 && (s.back() == L'\\' || s.back() == L'/')) s.pop_back();
    return s;
}

std::wstring folder(int csidl) {
    wchar_t buf[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(nullptr, csidl | CSIDL_FLAG_CREATE, nullptr, SHGFP_TYPE_CURRENT, buf))) return L"";
    return buf;
}

std::wstring self_path() {
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return buf;
}

bool exists(const std::wstring& p) {
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool make_dir(const std::wstring& dir) {
    return SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr) == ERROR_SUCCESS || exists(dir);
}

std::wstring reg_get(const std::wstring& key_name, const wchar_t* name) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, key_name.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return L"";
    wchar_t buf[MAX_PATH] = {};
    DWORD size = sizeof(buf) - sizeof(wchar_t), type = 0;
    const LONG r = RegQueryValueExW(key, name, nullptr, &type, reinterpret_cast<BYTE*>(buf), &size);
    RegCloseKey(key);
    return r == ERROR_SUCCESS && type == REG_SZ ? buf : L"";
}

void reg_set(HKEY key, const wchar_t* name, const std::wstring& value) {
    RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
                   // NOLINTNEXTLINE(bugprone-misplaced-widening-cast): size_t and DWORD are both 32 bit here
                   DWORD((value.size() + 1) * sizeof(wchar_t)));
}

void reg_set(HKEY key, const wchar_t* name, DWORD value) {
    RegSetValueExW(key, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value));
}

// The place of the last installation (Apps entry), else the default; the user's Start menu and desktop.
Layout user_layout() {
    Layout l;
    l.apps_key = kAppsKey;
    l.install_dir = reg_get(l.apps_key, L"InstallLocation");
    if (l.install_dir.empty()) {
        const std::wstring base = folder(CSIDL_LOCAL_APPDATA);  // never install relative to a drive root
        if (!base.empty()) l.install_dir = base + L"\\Programs\\re-funkflitzer";
    }
    l.start_menu_dir = folder(CSIDL_PROGRAMS) + L"\\re-funkflitzer";
    l.desktop_dir = folder(CSIDL_DESKTOPDIRECTORY);
    return l;
}

Layout test_layout(const std::wstring& root) {
    Layout l;
    l.install_dir = root + L"\\app";
    l.start_menu_dir = root + L"\\startmenu\\re-funkflitzer";
    l.desktop_dir = root + L"\\desktop";
    l.apps_key = kTestKey;
    l.uninstall_args = L" /testroot \"" + root + L"\"";
    return l;
}

std::wstring path_in(const wchar_t* name) {
    return g_layout.install_dir + L"\\" + name;
}

bool is_installed() {
    return !g_layout.install_dir.empty() && exists(path_in(kEngine));
}

bool running_from_copy() {
    return lstrcmpiW(self_path().c_str(), path_in(kSetup).c_str()) == 0;
}

bool write_payload(int id, const std::wstring& path) {
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));  // RT_RCDATA
    HGLOBAL h = res ? LoadResource(nullptr, res) : nullptr;
    const void* data = h ? LockResource(h) : nullptr;
    const DWORD size = res ? SizeofResource(nullptr, res) : 0;
    if (!data || !size) return false;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const bool ok = WriteFile(f, data, size, &written, nullptr) && written == size;
    CloseHandle(f);
    return ok;
}

bool make_link(const std::wstring& lnk, const std::wstring& target, const std::wstring& workdir) {
    IShellLinkW* sl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW,
                                reinterpret_cast<void**>(&sl))))
        return false;
    sl->SetPath(target.c_str());
    sl->SetWorkingDirectory(workdir.c_str());
    sl->SetIconLocation(target.c_str(), 0);
    sl->SetDescription(L"Funk-Flitzer with the re-funkflitzer engine");
    IPersistFile* pf = nullptr;
    const bool ok = SUCCEEDED(sl->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&pf))) &&
                    SUCCEEDED(pf->Save(lnk.c_str(), TRUE));
    if (pf) pf->Release();
    sl->Release();
    return ok;
}

// Installs for the game folder game. The text of a failure goes to error.
bool install(const std::wstring& game, bool desktop, std::wstring& error) {
    const std::wstring& dir = g_layout.install_dir;
    note(L"Installing to " + dir + L", game " + game);
    if (dir.empty() || !make_dir(dir)) {
        error = L"Could not create the folder " + dir + L".";
        return false;
    }
    if (!write_payload(IDR_ENGINE, path_in(kEngine)) || !write_payload(IDR_LAUNCHER, path_in(kLauncher))) {
        error = L"Could not write to " + dir + L". Is the game or the launcher still running? Close it and try again.";
        return false;
    }
    if (!write_payload(IDR_LICENSE, path_in(kLegal[0])) || !write_payload(IDR_NOTICE, path_in(kLegal[1]))) {
        error = L"Could not write the license files to " + dir + L".";
        return false;
    }
    // The launcher starts ready to play: the game folder goes into [launcher] of funkflitzer.ini through the launcher's
    // own code. Its other values (and [display], [sound] of the engine) stay as the player left them.
    const std::wstring ini = path_in(L"funkflitzer.ini");
    funk::launcher::Options options = funk::launcher::load_options(ini);
    options.game_dir = game;
    if (!funk::launcher::save_options(ini, options)) {
        error = L"Could not write " + ini + L".";
        return false;
    }
    // Copy of the setup for the uninstall. If the setup runs from there already, it stays.
    const std::wstring setup = path_in(kSetup);
    if (!running_from_copy() && !CopyFileW(self_path().c_str(), setup.c_str(), FALSE)) {
        error = L"Could not write " + setup + L".";
        return false;
    }
    const std::wstring launcher = path_in(kLauncher);
    if (!make_dir(g_layout.start_menu_dir) || !make_link(g_layout.start_menu_dir + L"\\" + kLink, launcher, dir)) {
        error = L"Could not create the Start menu shortcut.";
        return false;
    }
    if (desktop &&
        (!make_dir(g_layout.desktop_dir) || !make_link(g_layout.desktop_dir + L"\\" + kLink, launcher, dir))) {
        error = L"Could not create the desktop shortcut.";
        return false;
    }
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, g_layout.apps_key.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key,
                        nullptr) != ERROR_SUCCESS) {
        error = L"Could not write the Apps entry.";
        return false;
    }
    reg_set(key, L"DisplayName", L"re-funkflitzer");
    reg_set(key, L"DisplayVersion", widen(FUNKFLITZER_VERSION));
    reg_set(key, L"Publisher", L"re-funkflitzer");
    reg_set(key, L"DisplayIcon", launcher);
    reg_set(key, L"InstallLocation", dir);
    reg_set(key, L"UninstallString", L"\"" + setup + L"\" /uninstall" + g_layout.uninstall_args);
    reg_set(key, L"QuietUninstallString", L"\"" + setup + L"\" /S /uninstall" + g_layout.uninstall_args);
    reg_set(key, L"GameDir", game);
    reg_set(key, L"NoModify", 1);
    reg_set(key, L"NoRepair", 1);
    RegCloseKey(key);
    note(L"Installed");
    return true;
}

// Removes programs, logs, shortcuts and the Apps entry. funkflitzer.ini and save\ (players, keys) stay, and with them
// the folder.
bool uninstall(std::wstring& error) {
    const std::wstring& dir = g_layout.install_dir;
    note(L"Uninstalling from " + dir);
    if (dir.empty()) {
        error = L"The install folder is unknown. Remove re-funkflitzer under Apps and features.";
        return false;
    }
    for (const wchar_t* name : {kEngine, kLauncher}) {
        if (exists(path_in(name)) && !DeleteFileW(path_in(name).c_str())) {
            error = L"Could not remove " + path_in(name) + L". Is the game or the launcher still running?";
            return false;
        }
    }
    for (const wchar_t* name : kLogs) DeleteFileW(path_in(name).c_str());
    for (const wchar_t* name : kLegal) DeleteFileW(path_in(name).c_str());
    DeleteFileW((g_layout.start_menu_dir + L"\\" + kLink).c_str());
    RemoveDirectoryW(g_layout.start_menu_dir.c_str());
    DeleteFileW((g_layout.desktop_dir + L"\\" + kLink).c_str());
    RegDeleteKeyW(HKEY_CURRENT_USER, g_layout.apps_key.c_str());
    if (!g_layout.uninstall_args.empty()) RegDeleteKeyW(HKEY_CURRENT_USER, kTestKey);  // test run: only if empty
    if (!running_from_copy()) {
        DeleteFileW(path_in(kSetup).c_str());
        RemoveDirectoryW(dir.c_str());  // fails while ini or save are in it, which is intended
    }
    g_uninstalled = true;
    note(L"Uninstalled");
    return true;
}

// A running exe cannot delete itself. After the last message box (not before: if the player does not click in time,
// the exe still runs and del fails), a hidden cmd tries until it works (at most about 10 minutes), then removes the
// folder if it is empty. Its working folder lies outside the install folder, or it would hold it.
void remove_own_copy() {
    if (!g_uninstalled || !running_from_copy()) return;
    const std::wstring file = path_in(kSetup);
    const std::wstring command = L"cmd.exe /c for /l %i in (1,1,600) do (ping -n 2 127.0.0.1 & del /f /q \"" + file +
                                 L"\" & if not exist \"" + file + L"\" (rd \"" + g_layout.install_dir + L"\" & exit))";
    std::vector<wchar_t> line(command.begin(), command.end());
    line.push_back(0);
    wchar_t system[MAX_PATH] = {};
    GetSystemDirectoryW(system, MAX_PATH);
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    if (CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, system, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}

// Messages only outside background mode, always into the log.
int tell(HWND owner, const std::wstring& text, UINT flags, int unattended) {
    note(text);
    return background() ? unattended : MessageBoxW(owner, text.c_str(), kTitle, flags);
}

std::wstring game_field(HWND dlg) {
    wchar_t buf[MAX_PATH] = {};
    GetDlgItemTextW(dlg, IDC_GAME, buf, MAX_PATH);
    return trimmed(buf);
}

void refresh(HWND dlg) {
    const GameCheck c = check_game_dir(game_field(dlg));
    SetDlgItemTextW(dlg, IDC_STATUS, c.ok ? L"Game found. Ready to install." : c.problem.c_str());
    EnableWindow(GetDlgItem(dlg, IDOK), c.ok);
    EnableWindow(GetDlgItem(dlg, IDC_UNINSTALL), is_installed());
}

void browse(HWND dlg) {
    BROWSEINFOW bi = {};
    bi.hwndOwner = dlg;
    bi.lpszTitle = L"Choose the folder where Funk-Flitzer is installed";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    wchar_t path[MAX_PATH];
    if (SHGetPathFromIDListW(pidl, path)) SetDlgItemTextW(dlg, IDC_GAME, path);
    CoTaskMemFree(pidl);
}

void on_install(HWND dlg) {
    const std::wstring game = game_field(dlg);
    if (!check_game_dir(game).ok) return;
    std::wstring error;
    if (!install(game, IsDlgButtonChecked(dlg, IDC_DESKTOP) == BST_CHECKED, error)) {
        tell(dlg, error, MB_OK | MB_ICONERROR, IDOK);
        return;
    }
    refresh(dlg);
    const std::wstring done =
        L"re-funkflitzer " + widen(FUNKFLITZER_VERSION) +
        L" is installed. Start it from the Start menu (re-funkflitzer).\n\nOpen the launcher now?";
    if (tell(dlg, done, MB_YESNO | MB_ICONINFORMATION, IDNO) == IDYES) {
        ShellExecuteW(dlg, nullptr, path_in(kLauncher).c_str(), nullptr, g_layout.install_dir.c_str(), SW_SHOWNORMAL);
        DestroyWindow(dlg);
    }
}

void on_uninstall(HWND dlg) {
    const std::wstring question = L"Remove re-funkflitzer? Your settings and players in " + g_layout.install_dir +
                                  L" are kept.\n\nThe game itself is not touched.";
    if (tell(dlg, question, MB_YESNO | MB_ICONQUESTION, IDNO) != IDYES) return;
    std::wstring error;
    if (!uninstall(error)) {
        tell(dlg, error, MB_OK | MB_ICONERROR, IDOK);
        return;
    }
    tell(dlg, L"re-funkflitzer has been removed.", MB_OK | MB_ICONINFORMATION, IDOK);
    if (dlg) DestroyWindow(dlg);
}

// The window as a 32-bit BMP, also when it lies off all screens (PrintWindow).
bool save_shot(HWND dlg, const std::wstring& path) {
    RECT r = {};
    GetWindowRect(dlg, &r);
    const int w = r.right - r.left, h = r.bottom - r.top;
    BITMAPINFOHEADER bi = {};
    bi.biSize = sizeof(bi);
    bi.biWidth = w;
    bi.biHeight = h;  // bottom-up, like the file
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    void* bits = nullptr;
    HDC mem = CreateCompatibleDC(nullptr);
    HBITMAP dib = CreateDIBSection(mem, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!dib) {
        DeleteDC(mem);
        return false;
    }
    HGDIOBJ old = SelectObject(mem, dib);
    constexpr UINT kRenderFullContent = 2;  // PW_RENDERFULLCONTENT, newer than the XP headers
    bool ok = PrintWindow(dlg, mem, kRenderFullContent) != FALSE;
    GdiFlush();
    const DWORD bytes = DWORD(w) * DWORD(h) * 4;
    BITMAPFILEHEADER fh = {};
    fh.bfType = 0x4D42;  // "BM"
    fh.bfOffBits = sizeof(fh) + sizeof(bi);
    fh.bfSize = fh.bfOffBits + bytes;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD n = 0;
    ok = ok && f != INVALID_HANDLE_VALUE && WriteFile(f, &fh, sizeof(fh), &n, nullptr) &&
         WriteFile(f, &bi, sizeof(bi), &n, nullptr) && WriteFile(f, bits, bytes, &n, nullptr);
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    SelectObject(mem, old);
    DeleteObject(dib);
    DeleteDC(mem);
    return ok;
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

INT_PTR CALLBACK dialog_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM) {
    switch (msg) {  // NOLINT(bugprone-switch-missing-default-case): the rest is FALSE
        case WM_INITDIALOG:
            set_app_icon(dlg);
            SetWindowTextW(dlg, (std::wstring(kTitle) + L" " + widen(FUNKFLITZER_VERSION)).c_str());
            SetDlgItemTextW(dlg, IDC_GAME, (g_game.empty() ? reg_get(g_layout.apps_key, L"GameDir") : g_game).c_str());
            SetDlgItemTextW(dlg, IDC_TARGET,
                            (L"Installs for you only, without admin rights, to " + g_layout.install_dir).c_str());
            CheckDlgButton(dlg, IDC_DESKTOP, BST_CHECKED);
            refresh(dlg);
            if (!g_args.shot.empty() || g_args.quit) SetTimer(dlg, kShotTimer, 500, nullptr);  // after the first paint
            return background() ? FALSE : TRUE;  // FALSE: no focus, the window must not come to the front
        case WM_TIMER:
            KillTimer(dlg, kShotTimer);
            if (!g_args.shot.empty() && !save_shot(dlg, g_args.shot)) {
                note(L"Picture not saved: " + g_args.shot);
                g_failed = true;
            }
            DestroyWindow(dlg);
            return TRUE;
        case WM_COMMAND:
            switch (LOWORD(wp)) {  // NOLINT(bugprone-switch-missing-default-case): the rest is FALSE
                case IDC_GAME:
                    if (HIWORD(wp) == EN_CHANGE) refresh(dlg);
                    return TRUE;
                case IDC_BROWSE:
                    browse(dlg);
                    return TRUE;
                case IDOK:
                    on_install(dlg);
                    return TRUE;
                case IDC_UNINSTALL:
                    on_uninstall(dlg);
                    return TRUE;
                case IDCANCEL:
                    DestroyWindow(dlg);
                    return TRUE;
            }
            break;
    }
    return FALSE;
}

// The dialog is created hidden and shown by SetWindowPos in background mode: ShowWindow would take the start
// information of the caller for its first call (re-playbook, section 18).
int run_dialog() {
    HWND dlg = CreateDialogParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_SETUP), nullptr, dialog_proc, 0);
    if (!dlg) return 1;
    if (background())
        SetWindowPos(dlg, HWND_BOTTOM, re::kBackgroundPos, re::kBackgroundPos, 0, 0,
                     SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    else
        ShowWindow(dlg, SW_SHOWNORMAL);
    UpdateWindow(dlg);
    MSG m;
    while (IsWindow(dlg) && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(dlg, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    return g_failed ? 1 : 0;
}

Args parse_args() {
    Args a;
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; argv && i < argc; ++i) {
        const wchar_t* s = argv[i];
        const bool more = i + 1 < argc;
        if (lstrcmpiW(s, L"/S") == 0)
            a.quiet = true;
        else if (lstrcmpiW(s, L"/uninstall") == 0)
            a.uninstall = true;
        else if (lstrcmpiW(s, L"/desktop") == 0)
            a.desktop = true;
        else if (lstrcmpiW(s, L"/game") == 0 && more)
            a.game = trimmed(argv[++i]);
        else if (lstrcmpiW(s, L"/testroot") == 0 && more)
            a.test_root = trimmed(argv[++i]);
        else if (lstrcmpiW(s, L"-background") == 0)
            _wputenv_s(L"FUNKFLITZER_BACKGROUND", L"1");
        else if (lstrcmpiW(s, L"-shot") == 0 && more)
            a.shot = argv[++i];
        else if (lstrcmpiW(s, L"-quit") == 0)
            a.quit = true;
        // /force is accepted and ignored: no version is checked
    }
    if (argv) LocalFree(reinterpret_cast<HLOCAL>(argv));
    if (!a.shot.empty() || a.quit) _wputenv_s(L"FUNKFLITZER_BACKGROUND", L"1");
    return a;
}

int run_quiet() {
    std::wstring error;
    if (g_args.uninstall) return uninstall(error) ? 0 : (note(L"Error: " + error), 1);
    const GameCheck c = check_game_dir(g_args.game);
    if (!c.ok) {
        note(L"Checked " + g_args.game + L": " + c.problem);
        return 3;
    }
    return install(g_args.game, g_args.desktop, error) ? 0 : (note(L"Error: " + error), 1);
}

int run() {
    g_args = parse_args();
    g_layout = g_args.test_root.empty() ? user_layout() : test_layout(g_args.test_root);
    g_game = g_args.game;
    note(L"re-funkflitzer-setup " + widen(FUNKFLITZER_VERSION) + L" started");
    int code = 0;
    if (g_args.quiet)
        code = run_quiet();
    else if (g_args.uninstall)
        on_uninstall(nullptr);  // the Uninstall button of Apps and features
    else
        code = run_dialog();
    note(L"Done, exit code " + std::to_wstring(code));
    remove_own_copy();  // last, after all message boxes
    return code;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    CoInitialize(nullptr);
    const int code = run();
    CoUninitialize();
    return code;
}
