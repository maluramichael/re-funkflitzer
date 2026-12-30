#pragma once
// What one human driver holds, from the active device of the player and the game pad. Both race windows (Windows, SDL)
// use it.
#include <array>
#include <functional>

#include "data/controls.h"
#include "platform/input.h"
#include "platform/pad.h"
#include "sim/vehicle.h"

namespace funk::sim {

// The mouse as a stick that stays where it was pushed (GameInputManager::MoveAxis 0x0044d7e0, axis x and y of device
// 1). The original clears it only when the program starts: it also moves in the menus and in a pause, and a race begins
// with the deflection it has.
struct MouseStick {
    float x = 0;  // -1 to 1, right is positive
    float y = 0;  // -1 to 1, down is positive
    // 100 pixels are a full deflection.
    void move(int dx, int dy);
};

// The state of the devices in this pass.
struct DeviceInput {
    std::function<bool(int)> key_down;  // answers for a virtual key code
    MouseStick mouse;
    bool mouse_left = false;  // button1
    bool mouse_right = false;
    PadButtons pad;
    JoystickState joystick;  // the one the player drives with (ControlBindings::device), else at rest
    Tuning tuning;           // the dead spots and ranges of the tuning page
};

// What player 1 and 2 drive with, kept from race to race.
struct PlayerDevices {
    std::array<ControlBindings, 2> bindings;
    MouseStick mouse;  // the menus move it too
    bool mouse_left = false;
    bool mouse_right = false;
    Tuning tuning;  // the settings of the tuning page, kept by the window
    // The mouse since the last pass, in the menus and in a race.
    void take(const WindowInput& input);
    // The state for driver_keys and control_value, without the pad and the joystick.
    DeviceInput state(std::function<bool(int)> key_down) const;
};

// ControlMap::ScaleAxis (0x0044f810): how far an axis at `value` is held with the dead spot and range of its control in
// percent: 0 up to the dead spot, 1 at the range and linear between.
float scale_axis(float value, int dead_spot, int range);

// ControlMap::GetValue (0x0044f980): how far the active device holds a control, 0 to 1.
float control_value(const DeviceInput& input, const ControlBindings& bindings, DriveControl control);

// `bindings` nullptr: the arrows or W A S D and Space. What the active device holds counts, else the pad as far as it
// is pressed. The pad does nothing for a player with a joystick: it may be the same device.
DriverKeys driver_keys(const DeviceInput& input, const ControlBindings* bindings);

}  // namespace funk::sim
