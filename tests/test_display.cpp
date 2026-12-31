// Display and settings, invisible and without game data. Windows are created invisible or, in background mode, off
// all screens; input goes as messages to exactly that window, never SendInput or keybd_event.
#include <windows.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#include "core/background.h"
#include "core/settings.h"
#include "gfx/view.h"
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
    funk::Window window("test", 640, 360, funk::WindowMode::Windowed);
    const bool off = MonitorFromWindow(window.handle(), MONITOR_DEFAULTTONULL) == nullptr;
    const bool foreground = GetForegroundWindow() == window.handle();
    check(off, "visible window lies on no monitor");
    check(!foreground, "window is not in the foreground");
    check(window.width() == 640 && window.height() == 360, "client area 640x360");
    window.set_mode(funk::WindowMode::Borderless);
    check(window.width() == 640 && window.height() == 360, "in background mode borderless is only recorded");
}

RE_TEST(window_fits_the_work_area) {
    // 1920x1080 client on a Full HD screen: frame and taskbar would put the window over the edge
    funk::Window window("test", 20000, 20000, funk::WindowMode::Windowed, false);
    RECT work = {}, outer = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    GetWindowRect(window.handle(), &outer);
    check(outer.right - outer.left <= work.right - work.left && outer.bottom - outer.top <= work.bottom - work.top,
          "window not bigger than the work area");
    check(window.width() > 0 && window.height() > 0, "client area stays usable");
}

RE_TEST(window_alt_enter_switches_and_back) {
    funk::Window window("test", 640, 360, funk::WindowMode::Windowed, false);
    const re::Rect before = window.planned_rect();
    SendMessageW(window.handle(), WM_SYSKEYDOWN, VK_RETURN, 1 << 29);
    const bool borderless = window.mode() == funk::WindowMode::Borderless;
    const bool changed = window.take_mode_changed();
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(window.handle(), MONITOR_DEFAULTTONEAREST), &mi);
    const int mw = mi.rcMonitor.right - mi.rcMonitor.left, mh = mi.rcMonitor.bottom - mi.rcMonitor.top;
    const re::Rect full = window.planned_rect();  // an invisible window only records the mode
    const bool covers = full.right - full.left == mw && full.bottom - full.top == mh;
    const bool hidden = !IsWindowVisible(window.handle());
    check(borderless && changed, "Alt+Enter: borderless, change reported once");
    check(covers, "borderless covers the monitor " + std::to_string(mw) + "x" + std::to_string(mh));
    check(hidden, "invisible window stays invisible");
    SendMessageW(window.handle(), WM_SYSKEYDOWN, VK_RETURN, (1 << 29) | (1 << 30));  // repeat: nothing
    check(window.mode() == funk::WindowMode::Borderless, "a repeated key does not switch");
    SendMessageW(window.handle(), WM_SYSKEYDOWN, VK_RETURN, 1 << 29);
    const re::Rect after = window.planned_rect();
    const bool same = before.left == after.left && before.top == after.top && before.right == after.right &&
                      before.bottom == after.bottom;
    check(window.mode() == funk::WindowMode::Windowed && same, "back to the old placement");
    check(window.width() == 640 && window.height() == 360, "client area 640x360 again");
    check(SendMessageW(window.handle(), WM_SYSCHAR, VK_RETURN, 1 << 29) == 0, "Alt+Enter character swallowed");
}

RE_TEST(window_held_buttons_movement_and_releases) {
    const bool visible = false;
    funk::Window window("test", 640, 360, funk::WindowMode::Windowed, visible);
    window.take_input();
    const HWND h = window.handle();
    SendMessageW(h, WM_MOUSEMOVE, 0, MAKELPARAM(10, 20));
    SendMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 20));
    SendMessageW(h, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(10, 20));
    funk::WindowInput in = window.take_input();
    check(in.pressed && in.held && in.right_pressed && in.right_held, "both buttons down");

    SendMessageW(h, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(-5, 50));  // outside, the capture brings it
    in = window.take_input();
    check(!in.pressed && in.held && !in.right_pressed && in.right_held, "still down");
    check(in.mouse_dx == -15 && in.mouse_dy == 30, "the movement since the last call");

    SendMessageW(h, WM_LBUTTONUP, 0, MAKELPARAM(-5, 50));
    SendMessageW(h, WM_RBUTTONUP, 0, MAKELPARAM(-5, 50));
    SendMessageW(h, WM_KEYDOWN, VK_ESCAPE, 1);
    SendMessageW(h, WM_SYSKEYDOWN, VK_F10, 1);
    SendMessageW(h, WM_KEYUP, VK_ESCAPE, 0);
    SendMessageW(h, WM_SYSKEYUP, VK_F10, 0);
    in = window.take_input();
    check(!in.held && !in.right_held, "both released");
    check(in.released == std::vector<int>{VK_ESCAPE, VK_F10}, "two keys went up");
    check(window.take_input().released.empty(), "a release is taken once");
}

RE_TEST(window_double_click) {
    const bool visible = false;
    funk::Window window("test", 640, 360, funk::WindowMode::Windowed, visible);
    const auto click = [&window](int x, int y) {
        SendMessageW(window.handle(), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
        SendMessageW(window.handle(), WM_LBUTTONUP, 0, MAKELPARAM(x, y));
        return window.take_input();
    };
    const funk::WindowInput first = click(100, 100);
    check(first.pressed && !first.double_click && !first.held, "one click, both halves within one picture");
    const funk::WindowInput second = click(101, 100);
    check(second.pressed && second.double_click, "the second one close by is a double click");
    check(!click(101, 100).double_click, "a third one starts anew");
    check(!click(300, 100).double_click, "far away is no double click");
    check(!window.take_input().pressed, "a press is taken once");
}

RE_TEST(window_keys_text_and_focus) {
    const bool visible = false;
    funk::Window window("test", 640, 360, funk::WindowMode::Windowed, visible);
    window.take_input();
    const HWND h = window.handle();
    constexpr LPARAM kAlt = 1 << 29;
    SendMessageW(h, WM_KEYDOWN, 'A', 1);
    SendMessageW(h, WM_CHAR, 'a', 1);
    SendMessageW(h, WM_KEYDOWN, 'A', (1 << 30) | 1);
    SendMessageW(h, WM_CHAR, 'a', (1 << 30) | 1);
    SendMessageW(h, WM_KEYDOWN, VK_BACK, 1);
    SendMessageW(h, WM_CHAR, VK_BACK, 1);  // a control code is no text
    SendMessageW(h, WM_SYSKEYDOWN, VK_F10, 1);
    check(window.key_down('A') && window.key_down(VK_F10) && !window.key_down('B'), "held keys");
    check(!window.key_down(0) && !window.key_down(-1) && !window.key_down(256 + 'A'), "no such keys");
    funk::WindowInput in = window.take_input();
    std::string keys;
    for (const auto& k : in.keys) keys += std::to_string(k.vk) + "/" + std::to_string(k.ch) + " ";
    check(keys == "65/0 0/97 65/0 0/97 8/0 121/0 ", "keys and characters in order, with repeats: " + keys);

    SendMessageW(h, WM_SYSKEYDOWN, VK_MENU, kAlt | 1);
    SendMessageW(h, WM_SYSKEYDOWN, 'B', kAlt | 1);
    SendMessageW(h, WM_SYSCHAR, 'b', kAlt | 1);
    in = window.take_input();
    check(in.keys.empty(), "Alt and what is pressed with it are for Windows");
    SendMessageW(h, WM_SYSKEYUP, 'B', kAlt | 1);
    SendMessageW(h, WM_KEYUP, VK_MENU, 1);
    SendMessageW(h, WM_KEYDOWN, 'B', 1);
    check(window.take_input().keys.size() == 1, "after Alt the keys count again");

    SendMessageW(h, WM_KILLFOCUS, 0, 0);
    in = window.take_input();
    check(!in.focused && !window.key_down('A') && !window.key_down('B'), "without the focus no key is held");
    check(!window.take_input().focused, "the focus stays away");
    SendMessageW(h, WM_SETFOCUS, 0, 0);
    check(window.take_input().focused, "and comes back");
}

RE_TEST(window_asks_before_it_closes) {
    const bool visible = false;
    funk::Window window("test", 640, 360, funk::WindowMode::Windowed, visible);
    int asked = 0;
    bool answer = false;
    window.set_close_query([&] {
        ++asked;
        return answer;
    });
    SendMessageW(window.handle(), WM_CLOSE, 0, 0);
    check(window.pump_messages() && asked == 1, "asked once, the window stays");
    check(SendMessageW(window.handle(), WM_QUERYENDSESSION, 0, 0) != 0 && asked == 1,
          "the end of the Windows session is not asked about and not held up");
    answer = true;
    SendMessageW(window.handle(), WM_CLOSE, 0, 0);
    check(!window.pump_messages() && asked == 2, "closed");
    check(!window.pump_messages(), "and stays closed");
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

// The performance display lies on the shown picture only, in its corner. Off or disallowed (test runs) not one pixel
// differs.
RE_TEST(presenter_draws_the_performance_display_on_top) {
    const funk::Image frame = test_pattern(640, 480);
    funk::IndexedImage picture;
    picture.width = 640;
    picture.height = 480;
    picture.pixels.assign(640u * 480u, 1);
    funk::Palette pal{};
    pal[1] = 0xFF204060u;
    for (const char* name : {"gdi", "d3d9"}) {
        std::unique_ptr<funk::Presenter> presenter;
        try {
            presenter = funk::make_presenter(name, nullptr);
        } catch (const std::exception& e) {
            std::printf("skip  no Direct3D 9 device: %s\n", e.what());  // GitHub runner
            continue;
        }
        re::perf::Display display;
        presenter->set_overlay(&display);
        const std::string on = std::string(name) + ": ";
        funk::Image back;
        // how many pixels differ from `want`, in the top right quarter and everywhere else
        const auto differences = [&back](const funk::Image& want) {
            std::pair<int, int> count{0, 0};
            for (int y = 0; y < want.height; ++y)
                for (int x = 0; x < want.width; ++x) {
                    const std::size_t at = static_cast<std::size_t>(y) * want.width + x;
                    if (back.pixels[at] != want.pixels[at])
                        ++(x >= want.width / 2 && y < want.height / 2 ? count.first : count.second);
                }
            return count;
        };
        const auto shown = [&] {
            check(presenter->draw(frame) && presenter->read_back(back), on + "draws");
            return differences(frame);
        };
        check(shown() == std::pair(0, 0), on + "off: the frame");
        display.set_level(re::perf::Level::Small);
        const auto small = shown();
        check(small.first > 100 && small.second == 0, on + "small, top right only");
        display.set_level(re::perf::Level::Detailed);
        check(shown().first > small.first, on + "detailed is larger");

        const funk::Image want = funk::render_view(picture, pal, 640, 480, 320, 240, 1.0f);
        check(presenter->draw_view(picture, pal, 640, 480, 320, 240, 1.0f) && presenter->read_back(back), on + "view");
        const auto race = differences(want);
        check(race.first > 100 && race.second == 0, on + "on the race view too");

        display.set_allowed(false);
        check(shown() == std::pair(0, 0), on + "disallowed: the frame");
    }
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

RE_TEST(window_view_original_and_zoomed) {
    const funk::RaceView zoomed = funk::window_view(1920, 1080, 2400, 1800, 2.0f, false);
    check(zoomed.width == 533 && zoomed.height == 300, "zoom shows less of the track");
    const funk::RaceView original = funk::window_view(1920, 1080, 2400, 1800, 2.0f, true);
    check(original.width == 800 && original.height == 600 && original.scale == 1.8f, "original: 800 x 600, no zoom");
    const funk::RaceView none = funk::window_view(0, 0, 2400, 1800, 2.0f, false);
    check(none.width == 800 && none.height == 600 && none.scale == 1.0f, "a window without a size");
}

// A video frame is the race view enlarged like in a window of that size, so the cars are as big there (FUN-5621).
RE_TEST(enlarge_view_fills_the_video) {
    const funk::RaceView view = funk::race_view(1920, 1080, 2400, 1800, 1.0f);
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(view.width) * view.height, 1);
    for (int y = 0; y < 100; ++y) {
        for (int x = 0; x < 100; ++x) pixels[static_cast<std::size_t>(y) * view.width + x] = 2;
    }
    funk::Palette pal{};
    pal[1] = 1;
    pal[2] = 2;
    const funk::Image v = funk::enlarge_view(pixels, view, pal, 1920, 1080);
    check(v.width == 1920 && v.height == 1080, "1920x1080");
    check(v.at(178, 178) == 2 && v.at(182, 178) == 1 && v.at(178, 182) == 1, "100 track pixels are 180 in the video");
    check(v.at(1919, 1079) == 1, "no black edge");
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
        f << "[display]\nwidth = 1280\n[sound]\nsfx_volume = 40\nmusic_volume = 200\nengine_volume = x\n";
    }
    funk::Settings s = funk::load_settings(path);
    check(s.sound.sound == 40, "sound volume read");
    check(s.sound.music == 70 && s.sound.engine == 100 && s.sound.announcer == 100, "bad values keep the defaults");
    s.sound.music = 20;
    check(funk::save_settings(path, s), "save");
    const std::string text = read_all(path);
    check(text.find("[sound]\nsfx_volume = 40\nmusic_volume = 20\nengine_volume = 100\nmaster_volume = "
                    "100\nvoice_volume = 100") != std::string::npos,
          "the keys of the section are rewritten in place, the missing one appended");
    const funk::Settings again = funk::load_settings(path);
    check(again.sound.music == 20 && again.display.width == 1280, "read back with the display section");
    std::remove(path.c_str());
}
