#pragma once
// Input of one frame, the same for every window: the Win32 one (platform/window.h) and SDL on the Mac
// (app/sdl_input.h), and the state of a joystick or wheel (platform/joystick.h, app/sdl_joystick.h). No system header.
#include <array>
#include <vector>

namespace funk {

// What the user did since the last call of Window::take_input: the pointer in client pixels (-1 before it first came),
// the presses and state of the left and right button (a double click is a second press close in time and place) and
// the keys.
struct WindowInput {
    struct Key {
        int vk = 0;  // a virtual key (as WM_KEYDOWN has it), 0 for a typed character
        int ch = 0;  // a typed character from 0x20 on (as WM_CHAR has it)
        bool shift = false;
        bool ctrl = false;
    };
    int mouse_x = -1;
    int mouse_y = -1;
    int mouse_dx = 0;  // movement since the last call, also while the pointer is outside the page
    int mouse_dy = 0;
    bool pressed = false;
    bool double_click = false;
    bool held = false;  // the left button is down now
    bool right_pressed = false;
    bool right_held = false;
    bool focused = true;     // the window has the keyboard
    bool minimized = false;  // the window is out of sight
    std::vector<Key> keys;
    std::vector<int> released;  // virtual keys that went up
};

// What GameInputManager keeps of a joystick (DeviceState), all at rest if there is none.
struct JoystickState {
    bool present = false;
    std::array<float, 6> axis{};  // x y z r u v, -1 to 1
    int hat = 0;                  // center, up, right, down, left (g_hatNames)
    unsigned buttons = 0;         // button1 to button8 from bit 0
};

// The two conversions of GameInputManager::OnUpdate (0x0044d200).
// An axis from -32768..32767.
constexpr float device_axis(int value) {
    return static_cast<float>(value) * (1.0f / 32768);
}
// The hat from hundredths of degrees, 36000 and above is the center. The original rounds to the next quarter and takes
// the fifth one (from 315 degrees) for right instead of up.
constexpr int device_hat(unsigned angle) {
    if (angle >= 36000) return 0;
    const unsigned quarter = (angle + 4500) / 9000;
    return quarter == 4 ? 2 : static_cast<int>(quarter) + 1;
}

}  // namespace funk
