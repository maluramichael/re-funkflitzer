#pragma once
// The game window: the one of anvil with the two modes of this game and its input as one WindowInput per picture.
// Alt+Enter, the background mode (FUNKFLITZER_BACKGROUND) and the icon (resource 1) are anvil's. An invisible window
// (tests) only records its mode.
#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <utility>
#include <vector>

#include "core/settings.h"
#include "platform/input.h"
#include "re/win32/window.h"

namespace funk {

class Window {
public:
    Window(const char* title, int client_w, int client_h, WindowMode mode, bool visible = true)
        : Window(title, fitting_size(client_w, client_h), mode, visible) {}

    HWND handle() const { return window_.handle(); }
    WindowMode mode() const {
        return window_.mode() == re::WindowMode::Windowed ? WindowMode::Windowed : WindowMode::Borderless;
    }
    void set_mode(WindowMode mode) {
        window_.set_mode(mode == WindowMode::Borderless ? re::WindowMode::Borderless : re::WindowMode::Windowed);
    }
    // true once after Alt+Enter changed the mode (to save it).
    bool take_mode_changed() { return window_.take_mode_changed(); }
    re::Rect planned_rect() const { return window_.planned_rect(); }
    // The client area, 0 while the window is minimised: then nothing is drawn.
    int width() const { return window_.minimized() ? 0 : window_.width(); }
    int height() const { return window_.minimized() ? 0 : window_.height(); }

    // Handles the waiting messages; false once the window was closed.
    bool pump_messages() { return window_.pump_messages(); }
    // Asked when the window is to close; false keeps it open. Empty: it closes. The end of the Windows session is not
    // asked about: a question on the screen would hold it up.
    void set_close_query(std::function<bool()> ask) {
        if (!ask) return window_.set_close_query(nullptr);
        window_.set_event_hook([this](const void* message) {
            session_ends_ = static_cast<const MSG*>(message)->message == WM_QUERYENDSESSION;
            return false;
        });
        window_.set_close_query([this, ask = std::move(ask)] { return session_ends_ || ask(); });
    }

    // Whether the key with this virtual key code is down. Bindings also ask for codes that are no key.
    bool key_down(int vk) const { return vk > 0 && vk < 256 && window_.key_down(vk); }
    // The input since the last call, to be called for every picture; the pointer position and held buttons stay, the
    // rest is taken.
    WindowInput take_input() {
        WindowInput input;
        for (const re::WindowEvent& event : window_.take_events()) add(event, input);
        if (window_.mouse_seen()) {
            input.mouse_x = window_.mouse_x();
            input.mouse_y = window_.mouse_y();
        }
        window_.mouse_delta(input.mouse_dx, input.mouse_dy);
        input.held = window_.mouse_left();
        input.right_held = window_.mouse_right();
        input.focused = focused_;
        input.minimized = window_.minimized();
        return input;
    }

private:
    static constexpr DWORD kStyle = WS_OVERLAPPEDWINDOW;  // of anvil's window

    Window(const char* title, SIZE client, WindowMode mode, bool visible)
        : window_(title, client.cx, client.cy, options(visible)) {
        window_.set_paint([] {});  // the presenter fills every pixel, black in between would flicker
        window_.set_escape_closes(false);
        window_.set_text_input(true);
        set_mode(mode);
    }

    static re::WindowOptions options(bool visible) {
        re::WindowOptions out;
        out.background_env = "FUNKFLITZER_BACKGROUND";
        out.visible = visible;
        out.events = true;
        return out;
    }

    // A client area as big as the screen (1920x1080 on a Full HD monitor) leaves the frame and the taskbar over the
    // edge: the window must fit the work area, else the middle of the picture, where the camera keeps the car, is cut.
    static SIZE fitting_size(int client_w, int client_h) {
        RECT work = {}, frame = {};
        if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0)) return {client_w, client_h};
        AdjustWindowRect(&frame, kStyle, FALSE);
        return {std::min<LONG>(client_w, work.right - work.left - (frame.right - frame.left)),
                std::min<LONG>(client_h, work.bottom - work.top - (frame.bottom - frame.top))};
    }

    void add(const re::WindowEvent& event, WindowInput& input) {
        using Type = re::WindowEvent::Type;
        switch (event.type) {
            case Type::KeyDown:
                if (event.key == VK_MENU) alt_ = true;
                // Alt and what is pressed with it are for Windows (Alt+Tab must not skip the loading screen). F10 is
                // the F10 menu.
                if (!alt_ || event.key == VK_F10) input.keys.push_back({event.key, 0, event.shift, event.ctrl});
                break;
            case Type::KeyUp:
                if (event.key == VK_MENU) alt_ = false;
                input.released.push_back(event.key);
                break;
            case Type::Text:
                if (event.value >= 0x20) {
                    WindowInput::Key typed;
                    typed.ch = event.value;
                    input.keys.push_back(typed);
                }
                break;
            case Type::ButtonDown:
                if (event.key == VK_LBUTTON) {
                    input.pressed = true;
                    input.double_click = is_double_click(event.x, event.y);
                }
                if (event.key == VK_RBUTTON) input.right_pressed = true;
                break;
            case Type::FocusGained:
                focused_ = true;
                break;
            case Type::FocusLost:
                focused_ = alt_ = false;
                break;
            default:
                break;
        }
    }

    bool is_double_click(int x, int y) {
        const DWORD now = GetTickCount();
        const bool close_by = std::abs(x - last_press_at_.x) <= GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
                              std::abs(y - last_press_at_.y) <= GetSystemMetrics(SM_CYDOUBLECLK) / 2;
        const bool twice = close_by && now - last_press_ <= GetDoubleClickTime();
        last_press_ = twice ? 0 : now;
        last_press_at_ = {x, y};
        return twice;
    }

    re::win32::Window window_;
    bool session_ends_ = false;  // the message being handled is WM_QUERYENDSESSION
    bool focused_ = true;
    bool alt_ = false;  // held
    DWORD last_press_ = 0;
    POINT last_press_at_ = {};
};

}  // namespace funk
