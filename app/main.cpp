// funkflitzer.exe: the own engine. Stage 1 shows the backdrop of a track at the window size.
//   funkflitzer [-game <dir>] [-track <name>] [-size <w>x<h>] [-view <x>,<y>] [-renderer auto|d3d9|gdi]
//               [-shot <file.bmp>] [-quit] [-background]
// -game is the installed game (with the Data folder), default the current directory.
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <memory>
#include <string>

#include "core/background.h"
#include "gfx/view.h"
#include "platform/presenter.h"
#include "platform/window.h"
#include "re/log.h"
#include "world/track.h"

namespace {

struct Options {
    std::string game = ".";
    std::string track = "frogpond";
    std::string renderer = "auto";
    std::string shot;
    int width = 1920;
    int height = 1080;
    int view_x = -1;  // -1: middle of the backdrop
    int view_y = -1;
    bool quit = false;
};

std::string narrow(const wchar_t* s) {
    const int n = WideCharToMultiByte(CP_ACP, 0, s, -1, nullptr, 0, nullptr, nullptr);
    std::string out(n > 0 ? static_cast<std::size_t>(n - 1) : 0, '\0');
    if (n > 1) WideCharToMultiByte(CP_ACP, 0, s, -1, &out[0], n, nullptr, nullptr);
    return out;
}

bool parse(int argc, wchar_t** argv, Options& o, std::string& error) {
    for (int i = 1; i < argc; ++i) {
        const std::wstring a = argv[i];
        const bool has_value = i + 1 < argc;
        if (a == L"-quit") {
            o.quit = true;
        } else if (a == L"-background") {
            _wputenv_s(L"FUNKFLITZER_BACKGROUND", L"1");  // children inherit it
        } else if (!has_value) {
            error = "missing value or unknown switch: " + narrow(argv[i]);
            return false;
        } else if (a == L"-game") {
            o.game = narrow(argv[++i]);
        } else if (a == L"-track") {
            o.track = narrow(argv[++i]);
        } else if (a == L"-renderer") {
            o.renderer = narrow(argv[++i]);
        } else if (a == L"-shot") {
            o.shot = narrow(argv[++i]);
        } else if (a == L"-size") {
            if (std::swscanf(argv[++i], L"%dx%d", &o.width, &o.height) != 2 || o.width <= 0 || o.height <= 0) {
                error = "-size wants <w>x<h>";
                return false;
            }
        } else if (a == L"-view") {
            if (std::swscanf(argv[++i], L"%d,%d", &o.view_x, &o.view_y) != 2) {
                error = "-view wants <x>,<y>";
                return false;
            }
        } else {
            error = "unknown switch: " + narrow(argv[i]);
            return false;
        }
    }
    return true;
}

// Without this, Windows scales the window on a desktop with more than 100 % and the image is no longer 1:1.
void dpi_aware() {
    using Fn = BOOL(WINAPI*)();
    const auto fn = reinterpret_cast<Fn>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDPIAware"));
    if (fn) fn();  // not on XP
}

int fail(const std::string& message) {
    re::log_line("error: %s", message.c_str());
    if (!funk::background_mode()) MessageBoxA(nullptr, message.c_str(), "Funk-Flitzer", MB_ICONERROR);
    return 1;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    Options o;
    std::string error;
    if (!parse(__argc, __wargv, o, error)) return fail(error);
    dpi_aware();
    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string log = exe;
    re::log_open(log.substr(0, log.find_last_of("\\/") + 1) + "funkflitzer.log");  // next to the exe

    funk::Track track;
    if (!funk::load_track(o.game + "/Data", o.track, track, error)) return fail(error);
    const int cx = o.view_x >= 0 ? o.view_x : track.backdrop.width / 2;
    const int cy = o.view_y >= 0 ? o.view_y : track.backdrop.height / 2;
    re::log_line("track %s: backdrop %dx%d, view %dx%d at %d,%d", o.track.c_str(), track.backdrop.width,
                 track.backdrop.height, o.width, o.height, cx, cy);

    try {
        funk::Window window(L"Funk-Flitzer", o.width, o.height);
        std::unique_ptr<funk::Presenter> presenter = funk::make_presenter(o.renderer, window.hwnd());
        re::log_line("renderer: %s", presenter->name().c_str());
        const funk::Image frame = funk::render_view(track.backdrop, track.palette, o.width, o.height, cx, cy);
        bool shot_done = o.shot.empty();
        while (window.pump()) {
            const bool drawn = presenter->draw(frame);
            if (drawn && !shot_done) {
                funk::Image back;
                if (!presenter->read_back(back) || !funk::save_bmp(back, o.shot)) return fail("shot failed: " + o.shot);
                re::log_line("shot %s (%dx%d)", o.shot.c_str(), back.width, back.height);
                shot_done = true;
            }
            if (o.quit && shot_done) break;
            Sleep(drawn ? 1 : 15);
        }
    } catch (const std::exception& e) {
        return fail(e.what());
    }
    return 0;
}
