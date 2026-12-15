// funkflitzer.exe: the own engine. Today it shows the backdrop of a track at the window size.
//   funkflitzer [-game <dir>] [-track <name>] [-size <w>x<h>] [-mode windowed|borderless] [-zoom <f>]
//               [-view <x>,<y>] [-renderer auto|d3d9|gdi] [-shot <file.bmp>] [-quit] [-background]
// -game is the installed game (with the Data folder), default the current directory.
// Settings: command line before funkflitzer.ini (next to the exe) before default. -shot, -quit and background mode
// do not read the ini.
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <memory>
#include <string>

#include "core/background.h"
#include "core/settings.h"
#include "gfx/view.h"
#include "platform/presenter.h"
#include "platform/window.h"
#include "re/log.h"
#include "world/track.h"

namespace {

struct Options {
    std::string game = ".";
    std::string track = "frogpond";
    std::string shot;
    int view_x = -1;  // -1: middle of the backdrop
    int view_y = -1;
    bool quit = false;
    // values given on the command line, they win over the ini
    std::string renderer, mode, size, zoom;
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
        if (a == L"-quit") {
            o.quit = true;
            continue;
        }
        if (a == L"-background") {
            _wputenv_s(L"FUNKFLITZER_BACKGROUND", L"1");  // children inherit it
            continue;
        }
        std::string* target = a == L"-game"       ? &o.game
                              : a == L"-track"    ? &o.track
                              : a == L"-shot"     ? &o.shot
                              : a == L"-renderer" ? &o.renderer
                              : a == L"-mode"     ? &o.mode
                              : a == L"-size"     ? &o.size
                              : a == L"-zoom"     ? &o.zoom
                                                  : nullptr;
        if (a == L"-view" && i + 1 < argc) {
            if (std::swscanf(argv[++i], L"%d,%d", &o.view_x, &o.view_y) != 2) {
                error = "-view wants <x>,<y>";
                return false;
            }
        } else if (target && i + 1 < argc) {
            *target = narrow(argv[++i]);
        } else {
            error = "missing value or unknown switch: " + narrow(argv[i]);
            return false;
        }
    }
    return true;
}

// Command line values over the settings; false with a reason for a bad value.
bool apply(const Options& o, funk::DisplaySettings& d, std::string& error) {
    if (!o.renderer.empty()) d.renderer = o.renderer;
    if (!o.mode.empty() && !funk::parse_window_mode(o.mode, d.mode)) {
        error = "-mode wants windowed or borderless";
        return false;
    }
    if (!o.size.empty() &&
        (std::sscanf(o.size.c_str(), "%dx%d", &d.width, &d.height) != 2 || d.width <= 0 || d.height <= 0)) {
        error = "-size wants <w>x<h>";
        return false;
    }
    if (!o.zoom.empty()) {
        char* end = nullptr;
        d.zoom = std::strtof(o.zoom.c_str(), &end);
        if (*end != '\0' || d.zoom < 0.25f || d.zoom > 8.0f) {
            error = "-zoom wants a number from 0.25 to 8";
            return false;
        }
    }
    return true;
}

std::string exe_dir() {
    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    const std::string path = exe;
    return path.substr(0, path.find_last_of("\\/") + 1);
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
    re::log_open(exe_dir() + "funkflitzer.log");

    const bool unattended = !o.shot.empty() || o.quit || funk::background_mode();
    const std::string ini = exe_dir() + "funkflitzer.ini";
    funk::Settings settings = unattended ? funk::Settings{} : funk::load_settings(ini);
    if (!apply(o, settings.display, error)) return fail(error);
    const funk::DisplaySettings& d = settings.display;

    funk::Track track;
    if (!funk::load_track(o.game + "/Data", o.track, track, error)) return fail(error);
    const int cx = o.view_x >= 0 ? o.view_x : track.backdrop.width / 2;
    const int cy = o.view_y >= 0 ? o.view_y : track.backdrop.height / 2;
    re::log_line("track %s: backdrop %dx%d, centre %d,%d", o.track.c_str(), track.backdrop.width, track.backdrop.height,
                 cx, cy);

    try {
        funk::Window window(L"Funk-Flitzer", d.width, d.height, d.mode);
        std::unique_ptr<funk::Presenter> presenter = funk::make_presenter(d.renderer, window.hwnd(), d.vsync);
        re::log_line("renderer: %s, %s", presenter->name().c_str(), funk::to_string(window.mode()));
        bool shot_done = o.shot.empty();
        while (window.pump()) {
            if (window.take_mode_changed() && !unattended) {
                settings.display.mode = window.mode();
                funk::save_settings(ini, settings);
            }
            const int w = window.client_width(), h = window.client_height();
            bool drawn = false;
            if (w > 0 && h > 0) {
                const float zoom = funk::fill_zoom(w, h, track.backdrop.width, track.backdrop.height, d.zoom);
                drawn = presenter->draw(funk::render_view(track.backdrop, track.palette, w, h, cx, cy, zoom));
            }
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
