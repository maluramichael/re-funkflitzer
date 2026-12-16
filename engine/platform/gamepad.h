#pragma once
// An XInput gamepad as a second way to drive (the original reads joysticks through DirectInput with the bindings of
// control<n>.ini; the engine takes the first XInput pad with a fixed layout instead). The pad is read only while the
// window has the focus and never in background mode.
#include <windows.h>

#include <vector>

namespace funk {

struct PadButtons {
    bool accelerate = false;  // A or the right trigger
    bool brake = false;       // B or the left trigger
    bool left = false;        // the left stick or the pad
    bool right = false;
    bool fire = false;  // X or the right shoulder
    // for the menus
    bool up = false;  // the left stick or the pad
    bool down = false;
    bool confirm = false;  // A
    bool back = false;     // B
    // how far, 0 to 1, for driving: a button 1, a trigger or the stick past its dead zone in between
    float accelerate_value = 0.0f;
    float brake_value = 0.0f;
    float left_value = 0.0f;
    float right_value = 0.0f;
};

// XINPUT_GAMEPAD as numbers: buttons, triggers 0..255, stick -32768..32767
struct PadState {
    unsigned buttons = 0;
    int left_trigger = 0;
    int right_trigger = 0;
    int stick_x = 0;
    int stick_y = 0;  // up is positive
};

// The layout above; the triggers and the stick count past a third of their way (the "GamePad" switch of the original,
// digital input, takes > 0.1; a third leaves the rest of a worn stick out).
PadButtons pad_buttons(const PadState& state);

// The keys a pad presses in the menus, an addition of the engine: the pad and the stick are the arrows, A is Return
// and B is Escape, each once when it goes down between `before` and `now`.
std::vector<int> pad_menu_keys(const PadButtons& before, const PadButtons& now);

class Gamepad {
public:
    Gamepad();
    ~Gamepad();
    Gamepad(const Gamepad&) = delete;
    Gamepad& operator=(const Gamepad&) = delete;

    // The pad `index` among the connected ones (0 the first), all false if there is none, no XInput or `window` does
    // not have the focus.
    PadButtons read(HWND window, int index = 0) const;

private:
    HMODULE library_ = nullptr;
    using GetState = DWORD(WINAPI*)(DWORD, void*);
    GetState get_state_ = nullptr;
};

}  // namespace funk
