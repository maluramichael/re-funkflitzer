// Display and settings, invisible and without game data. Windows are created invisible or, in background mode, off
// all screens; input goes as messages to exactly that window, never SendInput or keybd_event.
#include <windows.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "core/background.h"
#include "core/settings.h"
#include "gfx/view.h"
#include "platform/gamepad.h"
#include "platform/presenter.h"
#include "platform/window.h"
#include "re/test.h"

using re::test::check;

namespace {

std::string temp_file(const char* name) {
    char dir[MAX_PATH] = {};
    GetTempPathA(MAX_PATH, dir);
    return std::string(dir) + name;
}

std::string read_all(const std::string& path) {
    std::ifstream in(path);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

funk::Image test_pattern(int w, int h) {
    funk::Image img(w, h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            img.pixels[static_cast<std::size_t>(y) * w + x] =
                0xFF000000u | static_cast<std::uint32_t>((x * 7) & 0xff) << 16 | static_cast<std::uint32_t>(y & 0xff);
    return img;
}

}  // namespace

RE_TEST(window_background_is_off_screen) {
    check(funk::background_mode(), "test runs in background mode");
    funk::Window window(L"test", 640, 360, funk::WindowMode::Windowed);
    const bool off = MonitorFromWindow(window.hwnd(), MONITOR_DEFAULTTONULL) == nullptr;
    const bool foreground = GetForegroundWindow() == window.hwnd();
    check(off, "visible window lies on no monitor");
    check(!foreground, "window is not in the foreground");
    check(window.client_width() == 640 && window.client_height() == 360, "client area 640x360");
    check(!window.set_mode(funk::WindowMode::Borderless), "no borderless for a visible window in background mode");
}

RE_TEST(window_fits_the_work_area) {
    // 1920x1080 client on a Full HD screen: frame and taskbar would put the window over the edge
    funk::Window window(L"test", 20000, 20000, funk::WindowMode::Windowed, false);
    RECT work = {}, outer = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    GetWindowRect(window.hwnd(), &outer);
    check(outer.right - outer.left <= work.right - work.left && outer.bottom - outer.top <= work.bottom - work.top,
          "window not bigger than the work area");
    check(window.client_width() > 0 && window.client_height() > 0, "client area stays usable");
}

RE_TEST(window_alt_enter_switches_and_back) {
    funk::Window window(L"test", 640, 360, funk::WindowMode::Windowed, false);
    RECT before = {};
    GetWindowRect(window.hwnd(), &before);
    SendMessageW(window.hwnd(), WM_SYSKEYDOWN, VK_RETURN, 1 << 29);
    const bool borderless = window.mode() == funk::WindowMode::Borderless;
    const bool changed = window.take_mode_changed();
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(window.hwnd(), MONITOR_DEFAULTTONEAREST), &mi);
    const int mw = mi.rcMonitor.right - mi.rcMonitor.left, mh = mi.rcMonitor.bottom - mi.rcMonitor.top;
    const bool covers = window.client_width() == mw && window.client_height() == mh;
    const bool hidden = !IsWindowVisible(window.hwnd());
    check(borderless && changed, "Alt+Enter: borderless, change reported once");
    check(covers, "borderless covers the monitor " + std::to_string(mw) + "x" + std::to_string(mh));
    check(hidden, "invisible window stays invisible");
    SendMessageW(window.hwnd(), WM_SYSKEYDOWN, VK_RETURN, (1 << 29) | (1 << 30));  // repeat: nothing
    check(window.mode() == funk::WindowMode::Borderless, "a repeated key does not switch");
    SendMessageW(window.hwnd(), WM_SYSKEYDOWN, VK_RETURN, 1 << 29);
    RECT after = {};
    GetWindowRect(window.hwnd(), &after);
    const bool same = EqualRect(&before, &after) != 0;
    check(window.mode() == funk::WindowMode::Windowed && same, "back to the old placement");
    check(window.client_width() == 640 && window.client_height() == 360, "client area 640x360 again");
    check(SendMessageW(window.hwnd(), WM_SYSCHAR, VK_RETURN, 1 << 29) == 0, "Alt+Enter character swallowed");
}

RE_TEST(presenter_d3d9_equals_gdi) {
    const funk::Image frame = test_pattern(320, 200);
    funk::Image gdi_back, d3d_back;
    auto gdi = funk::make_presenter("gdi", nullptr);
    check(gdi->draw(frame) && gdi->read_back(gdi_back), "GDI draws and reads back");
    std::unique_ptr<funk::Presenter> d3d;
    try {
        d3d = funk::make_presenter("d3d9", nullptr);
    } catch (const std::exception& e) {
        std::printf("skip  no Direct3D 9 device: %s\n", e.what());  // GitHub runner
        return;
    }
    check(d3d->draw(frame) && d3d->read_back(d3d_back), "Direct3D 9 draws and reads back");
    check(d3d_back.width == 320 && d3d_back.height == 200, "read back 320x200");
    check(d3d_back.pixels == frame.pixels && gdi_back.pixels == frame.pixels, "both pixel-identical to the frame");
}

// The view on the graphics card shows the pixels of render_view: whole and broken zooms, clamped middles, a picture
// smaller than the window (black around it), a changed palette and picture.
RE_TEST(presenter_view_equals_software) {
    std::unique_ptr<funk::Presenter> d3d;
    try {
        d3d = funk::make_presenter("d3d9", nullptr);
    } catch (const std::exception& e) {
        std::printf("skip  no Direct3D 9 device: %s\n", e.what());  // GitHub runner
        return;
    }
    funk::IndexedImage picture;
    picture.width = 601;
    picture.height = 449;
    picture.pixels.resize(static_cast<std::size_t>(picture.width) * picture.height);
    for (std::size_t i = 0; i < picture.pixels.size(); ++i)
        picture.pixels[i] = static_cast<std::uint8_t>(i * 7 + i / 601);
    funk::Palette pal{};
    for (std::uint32_t i = 0; i < 256; ++i) pal[i] = 0xFF000000u | (i << 16) | ((255 - i) << 8) | ((i * 3) & 0xff);

    struct Case {
        int w, h, cx, cy;
        float zoom;
    };
    const Case cases[] = {{320, 200, 300, 224, 1.0f}, {320, 200, 0, 0, 1.6f},       {1920, 1080, 300, 224, 3.2f},
                          {640, 480, 600, 448, 1.2f}, {800, 600, 300, 224, 1.0f},   {1000, 700, 123, 321, 1.3333334f},
                          {333, 217, 77, 99, 0.7f},   {1280, 1024, 300, 224, 2.0f}, {1280, 1024, 301, 225, 2.0f}};
    for (std::size_t n = 0; n < std::size(cases); ++n) {
        const Case& c = cases[n];
        if (n == std::size(cases) - 1) {  // the last one: new colours and a new picture at unchanged sizes
            for (std::uint32_t& colour : pal) colour ^= 0x00ffffffu;
            for (std::uint8_t& p : picture.pixels) p = static_cast<std::uint8_t>(p + 1);
        }
        const std::string name = "case " + std::to_string(n);
        const funk::Image want = funk::render_view(picture, pal, c.w, c.h, c.cx, c.cy, c.zoom);
        funk::Image got;
        check(d3d->draw_view(picture, pal, c.w, c.h, c.cx, c.cy, c.zoom) && d3d->read_back(got), name + " draws");
        check(d3d->view_on_card(), name + " on the graphics card");
        check(got.width == c.w && got.height == c.h && got.pixels == want.pixels, name + " pixel-identical");
    }
}

RE_TEST(view_zoom_and_fill) {
    check(funk::fill_zoom(1920, 1080, 2400, 1800, 1.0f) == 1.0f, "1080p: 1:1");
    check(funk::fill_zoom(3840, 2160, 2400, 1800, 1.0f) == 1.6f, "4K: zoom 1.6 so the backdrop fills the width");
    check(funk::fill_zoom(1920, 1080, 2400, 1800, 2.0f) == 2.0f, "a larger zoom stays");
    funk::IndexedImage b;
    b.width = 4;
    b.height = 4;
    for (int i = 0; i < 16; ++i) b.pixels.push_back(static_cast<std::uint8_t>(i));
    funk::Palette pal{};
    for (std::size_t i = 0; i < pal.size(); ++i) pal[i] = static_cast<std::uint32_t>(i);
    // zoom 2 on a 4x4 target: the middle 2x2 of the backdrop, each pixel twice
    const funk::Image v = funk::render_view(b, pal, 4, 4, 2, 2, 2.0f);
    check(v.at(0, 0) == 5 && v.at(1, 1) == 5 && v.at(2, 0) == 6 && v.at(3, 3) == 10, "zoom 2 doubles the middle");
}

// The race shows the original's 800x600 around the car, enlarged to the window, never the whole track (FUN-5578).
RE_TEST(race_view_keeps_the_original_scale) {
    struct Case {
        int w, h;
        float zoom;
        int view_w, view_h;
    };
    for (const Case& c :
         {Case{800, 600, 1.0f, 800, 600}, Case{640, 480, 1.0f, 800, 600}, Case{1024, 768, 1.0f, 1024, 768},
          Case{1920, 1080, 1.0f, 1067, 600}, Case{2576, 1378, 1.0f, 1288, 689}, Case{2560, 1440, 1.0f, 1280, 720},
          Case{3840, 2160, 1.0f, 1280, 720}, Case{1920, 1080, 2.0f, 533, 300}, Case{1920, 1080, 8.0f, 427, 240}}) {
        const funk::RaceView v = funk::race_view(c.w, c.h, 2400, 1800, c.zoom);
        const std::string name = std::to_string(c.w) + "x" + std::to_string(c.h) + " zoom " + std::to_string(c.zoom);
        check(v.width == c.view_w && v.height == c.view_h,
              name + ": view " + std::to_string(v.width) + "x" + std::to_string(v.height));
        check(v.width * v.scale > c.w - 0.01f && v.height * v.scale > c.h - 0.01f,
              name + ": the view fills the window");
    }
}

RE_TEST(settings_keep_unknown_lines) {
    const std::string path = temp_file("funkflitzer_test_settings.ini");
    {
        std::ofstream f(path, std::ios::trunc);
        f << "; comment\n[display]\nwidth = 1280\nfoo = bar\nwindow = borderless\nzoom = 1.5\n[mods]\nlist = a\n";
    }
    funk::Settings s = funk::load_settings(path);
    check(s.display.width == 1280 && s.display.height == 1080, "width read, height default");
    check(s.display.mode == funk::WindowMode::Borderless && s.display.zoom == 1.5f, "mode and zoom read");
    check(!s.original, "original mode is off by default");
    s.display.mode = funk::WindowMode::Windowed;
    s.display.height = 720;
    s.original = true;
    check(funk::save_settings(path, s), "save");
    const std::string text = read_all(path);
    check(text.find("; comment") != std::string::npos && text.find("foo = bar") != std::string::npos &&
              text.find("[mods]\nlist = a") != std::string::npos,
          "unknown lines kept");
    const funk::Settings again = funk::load_settings(path);
    check(again.display.mode == funk::WindowMode::Windowed && again.display.height == 720 &&
              again.display.width == 1280 && again.original,
          "written values read back");
    std::remove(path.c_str());
    const funk::Settings missing = funk::load_settings(path);
    check(missing.display.width == 1920 && missing.display.renderer == "auto", "missing file: defaults");
}

RE_TEST(settings_sound_volumes) {
    const std::string path = temp_file("funkflitzer_test_sound.ini");
    {
        std::ofstream f(path, std::ios::trunc);
        f << "[display]\nwidth = 1280\n[sound]\nsound_volume = 40\nmusic_volume = 200\nengine_volume = x\n";
    }
    funk::Settings s = funk::load_settings(path);
    check(s.sound.sound == 40, "sound volume read");
    check(s.sound.music == 70 && s.sound.engine == 100 && s.sound.announcer == 100, "bad values keep the defaults");
    s.sound.music = 20;
    check(funk::save_settings(path, s), "save");
    const std::string text = read_all(path);
    check(text.find("[sound]\nsound_volume = 40\nmusic_volume = 20\nengine_volume = 100\nannouncer_volume = 100") !=
              std::string::npos,
          "the keys of the section are rewritten in place, the missing one appended");
    const funk::Settings again = funk::load_settings(path);
    check(again.sound.music == 20 && again.display.width == 1280, "read back with the display section");
    std::remove(path.c_str());
}

// The layout of the gamepad: buttons, triggers and the stick past a third of their way.
RE_TEST(gamepad_layout) {
    funk::PadState s;
    funk::PadButtons b = funk::pad_buttons(s);
    check(!b.accelerate && !b.brake && !b.left && !b.right && !b.fire, "a pad at rest");
    s.right_trigger = 200;
    s.stick_x = -20000;
    s.buttons = 0x0200;
    b = funk::pad_buttons(s);
    check(b.accelerate && !b.brake && b.left && !b.right && b.fire, "trigger, stick left, shoulder");
    s = {};
    s.left_trigger = 80;  // less than a third
    s.stick_x = 10000;
    s.buttons = 0x2000 | 0x0008;
    b = funk::pad_buttons(s);
    check(!b.accelerate && b.brake && b.right && !b.fire, "B brakes, the pad steers, a light touch does nothing");
    // in the menus: the stick down and A, once each when they go down
    funk::PadState m;
    m.stick_y = -30000;
    m.buttons = 0x1000;
    const funk::PadButtons pressed = funk::pad_buttons(m);
    const std::vector<int> keys = funk::pad_menu_keys(funk::PadButtons{}, pressed);
    check(keys == std::vector<int>{VK_DOWN, VK_RETURN}, "down and Return");
    check(funk::pad_menu_keys(pressed, pressed).empty(), "held: nothing more");
    // analog for driving: half the trigger is half the throttle, the stick inside its dead zone nothing
    funk::PadState a;
    a.right_trigger = 128;
    a.stick_x = 5000;
    funk::PadButtons drive = funk::pad_buttons(a);
    check(drive.accelerate_value > 0.49f && drive.accelerate_value < 0.51f && drive.right_value == 0.0f,
          "half the trigger, the stick in its dead zone");
    a.stick_x = -32768;
    a.buttons = 0x1000;
    drive = funk::pad_buttons(a);
    check(drive.left_value == 1.0f && drive.accelerate_value == 1.0f, "the stick all the way, A full throttle");
}
