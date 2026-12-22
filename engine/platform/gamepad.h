#pragma once
// An XInput gamepad as a second way to drive (the original reads joysticks through DirectInput with the bindings of
// control<n>.ini; the engine takes the first XInput pad with a fixed layout instead). The pad is read only while the
// window has the focus and never in background mode.
#include <windows.h>

#include <vector>

#include "platform/pad.h"

namespace funk {

class Gamepad {
public:
    Gamepad();
    ~Gamepad();
    Gamepad(const Gamepad&) = delete;
    Gamepad& operator=(const Gamepad&) = delete;

    // The pad `index` among the connected ones (0 the first), all false if there is none, no XInput or `window` does
    // not have the focus.
    PadButtons read(HWND window, int index = 0) const;
    // The menu keys the first pad pressed since the last call (pad_menu_keys).
    std::vector<int> menu_keys(HWND window);

private:
    HMODULE library_ = nullptr;
    using GetState = DWORD(WINAPI*)(DWORD, void*);
    GetState get_state_ = nullptr;
    PadButtons menu_before_;
};

}  // namespace funk
