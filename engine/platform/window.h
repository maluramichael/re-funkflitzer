#pragma once
// The game window. Two modes: windowed and borderless (WS_POPUP over the monitor the window is on, no display mode
// change). Alt+Enter switches between them and back to the last window placement.
// Background mode: created off all screens and never activated; a visible window never goes borderless there.
// An invisible window (tests) switches modes without being shown.
#include <windows.h>

#include <array>
#include <functional>
#include <vector>

#include "core/settings.h"

namespace funk {

// What the user did since the last call of Window::take_input: the pointer in client pixels (-1 while it is outside),
// the presses of the left button (a double click is a second press close in time and place) and the keys.
struct WindowInput {
    struct Key {
        int vk = 0;  // a virtual key (WM_KEYDOWN), 0 for a typed character
        int ch = 0;  // a typed character from 0x20 on (WM_CHAR)
        bool shift = false;
        bool ctrl = false;
    };
    int mouse_x = -1;
    int mouse_y = -1;
    bool pressed = false;
    bool double_click = false;
    std::vector<Key> keys;
};

class Window {
public:
    Window(const wchar_t* title, int client_w, int client_h, WindowMode mode, bool visible = true);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    HWND hwnd() const { return hwnd_; }
    WindowMode mode() const { return mode_; }
    // false if refused (background mode with a visible window).
    bool set_mode(WindowMode mode);
    int client_width() const;
    int client_height() const;
    // Handles the waiting messages; false once the window was closed.
    bool pump();
    // Asked when the window is to close (WM_CLOSE); false keeps it open. Empty: it closes.
    std::function<bool()> on_close;
    // The input since the last call; the pointer position stays, the presses and keys are taken.
    WindowInput take_input();
    // true once after Alt+Enter changed the mode (to save it).
    bool take_mode_changed();
    // Whether the key with this virtual key code is down, from the key messages of the window (they also come when a
    // test posts them to a window in the background).
    bool key_down(int vk) const { return vk > 0 && vk < 256 && keys_[static_cast<std::size_t>(vk)]; }

private:
    static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);

    HWND hwnd_ = nullptr;
    bool visible_;
    WindowMode mode_ = WindowMode::Windowed;
    WINDOWPLACEMENT placement_ = {};  // of the windowed mode, kept while borderless
    bool mode_changed_ = false;
    std::array<bool, 256> keys_{};
    WindowInput input_;
    DWORD last_press_ = 0;
    POINT last_press_at_ = {};
};

}  // namespace funk
