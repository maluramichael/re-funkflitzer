#pragma once
// The fixed layout of a game pad, the same for XInput (app/window_race.h) and SDL (app/sdl_gamepad.h): what the
// buttons, triggers and the stick do in a race and in the menus. The pad itself is the one of anvil. No system header.
#include <vector>

#include "re/gamepad.h"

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

// The layout above; the triggers and the stick count past a third of their way (the "GamePad" switch of the original,
// digital input, takes > 0.1; a third leaves the rest of a worn stick out).
PadButtons pad_buttons(const re::GamepadState& state);

// The keys a pad presses in the menus, an addition of the engine: the pad and the stick are the arrows, A is Return
// and B is Escape, each once when it goes down between `before` and `now`.
std::vector<int> pad_menu_keys(const PadButtons& before, const PadButtons& now);

// The pad `index` among the present ones (0 the first) of the `seats` seats a reader of anvil has; not present if there
// are fewer. `read(seat)` gives the re::GamepadState of one seat.
template <class Read>
re::GamepadState nth_pad(Read read, int seats, int index) {
    for (int seat = 0; seat < seats; ++seat) {
        const re::GamepadState state = read(seat);
        if (state.present && index-- == 0) return state;
    }
    return {};
}

}  // namespace funk
