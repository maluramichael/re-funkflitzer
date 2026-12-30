#pragma once
// Input of one frame, the same for every window: the Win32 one (platform/window.h) and SDL on the Mac
// (app/sdl_input.h). No system header.
#include <vector>

namespace funk {

// What the user did since the last call of Window::take_input: the pointer in client pixels (-1 while it is outside),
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
    std::vector<Key> keys;
    std::vector<int> released;  // virtual keys that went up
};

}  // namespace funk
