#pragma once
// Input of one frame, the same for every window: the Win32 one (platform/window.h) and SDL on the Mac
// (app/sdl_input.h). No system header.
#include <vector>

namespace funk {

// What the user did since the last call of Window::take_input: the pointer in client pixels (-1 while it is outside),
// the presses of the left button (a double click is a second press close in time and place) and the keys.
struct WindowInput {
    struct Key {
        int vk = 0;  // a virtual key (as WM_KEYDOWN has it), 0 for a typed character
        int ch = 0;  // a typed character from 0x20 on (as WM_CHAR has it)
        bool shift = false;
        bool ctrl = false;
    };
    int mouse_x = -1;
    int mouse_y = -1;
    bool pressed = false;
    bool double_click = false;
    std::vector<Key> keys;
};

}  // namespace funk
