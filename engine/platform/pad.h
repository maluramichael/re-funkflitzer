#pragma once
// The fixed layout of a game pad, the same for XInput (platform/gamepad.h) and SDL on the Mac (app/sdl_gamepad.h):
// what the buttons, triggers and the stick do in a race and in the menus. No system header.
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

// PadState::buttons, the bits of XINPUT_GAMEPAD
enum PadBit : unsigned {
    kPadUp = 0x0001,
    kPadDown = 0x0002,
    kPadLeft = 0x0004,
    kPadRight = 0x0008,
    kPadShoulderRight = 0x0200,
    kPadA = 0x1000,
    kPadB = 0x2000,
    kPadX = 0x4000,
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

}  // namespace funk
