#pragma once
// The game window with a client area of a fixed size. In background mode it is created off all screens and never
// activated (re::kBackgroundPos).
#include <windows.h>

namespace funk {

class Window {
public:
    Window(const wchar_t* title, int client_w, int client_h);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    HWND hwnd() const { return hwnd_; }
    // Handles the waiting messages; false once the window was closed.
    bool pump();

private:
    HWND hwnd_ = nullptr;
};

}  // namespace funk
