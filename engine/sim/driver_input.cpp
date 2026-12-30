#include "sim/driver_input.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

#include "re/vk.h"

namespace funk::sim {

namespace {

// A control as ControlMap sees it: down or not, and how far.
struct Held {
    bool down = false;
    float value = 0;
};

// Binding::GetAxisValue (0x0044cc10): the deflection in the direction of the binding, else 0
float axis_value(const DeviceInput& input, int device, const Binding& binding) {
    float value = 0;
    if (device >= kFirstJoystick) {
        value = input.joystick.axis[static_cast<std::size_t>(binding.code)];
    } else if (device == kMouseDevice && binding.code <= 1) {
        value = binding.code == 0 ? input.mouse.x : input.mouse.y;
    }
    return (value < 0) == (binding.direction < 0) ? value : 0;
}

bool button_down(const DeviceInput& input, int device, int button) {
    if (device >= kFirstJoystick) return ((input.joystick.buttons >> button) & 1u) != 0;
    return (button == 0 && input.mouse_left) || (button == 1 && input.mouse_right);
}

// Binding::IsDown (0x0044cc80)
bool is_down(const DeviceInput& input, int device, const Binding& binding) {
    constexpr float kAxisDeadZone = 0.1f;  // g_axisDeadZone (0x0046382c)
    switch (binding.type) {
        case Binding::Type::kKey:
            return input.key_down(binding.code);
        case Binding::Type::kButton:
            return button_down(input, device, binding.code);
        case Binding::Type::kAxis:
            return std::fabs(axis_value(input, device, binding)) > kAxisDeadZone;
        case Binding::Type::kHat:
            return device >= kFirstJoystick && input.joystick.hat == binding.code;  // the mouse has none
    }
    return false;
}

// The tuning of a control; the others keep what g_controlInfo starts with.
AxisTuning tuning_of(const Tuning& tuning, DriveControl control) {
    const auto index = static_cast<std::size_t>(control);
    return index < tuning.size() ? tuning[index] : AxisTuning{};
}

// ControlMap::GetControlValue (0x0044f8d0): every word of the active device has to be down, the first axis among them
// gives the value.
Held held_control(const DeviceInput& input, const ControlBindings& bindings, DriveControl control) {
    const AxisTuning tuning = tuning_of(input.tuning, control);
    std::istringstream words(bindings.active_words(control));
    std::optional<float> axis;
    bool any = false;
    for (std::string word; words >> word;) {
        const std::optional<Binding> binding = parse_binding(bindings.device, word);
        // ControlMap::AddBinding (0x0044fca0) does not take the centre of a hat
        if (!binding || (binding->type == Binding::Type::kHat && binding->code == 0)) continue;
        if (!is_down(input, bindings.device, *binding)) return {};
        any = true;
        if (!axis && binding->type == Binding::Type::kAxis)
            axis = scale_axis(axis_value(input, bindings.device, *binding), tuning.dead_spot, tuning.range);
    }
    return any ? Held{true, axis.value_or(1.0f)} : Held{};
}

}  // namespace

// Only the dead zone is stored as a float, the rest stays in registers.
float scale_axis(float value, int dead_spot, int range) {
    constexpr double kPercent = 0.01f;
    const float dead_zone = static_cast<float>(dead_spot * kPercent);
    const double width = range * kPercent - dead_zone;
    const double scale = width > 0.01f ? 1.0 / width : 100.0;  // as the original: a range that ends at the dead zone
    return static_cast<float>(std::max(0.0, std::fabs(static_cast<double>(value)) - dead_zone) * scale);
}

void MouseStick::move(int dx, int dy) {
    // MoveAxis first stores the offset from the middle of the window and then overwrites it with this sum
    const auto push = [](float axis, int pixels) {
        const double moved = pixels * static_cast<double>(0.01f) + axis;
        return std::clamp(static_cast<float>(moved), -1.0f, 1.0f);
    };
    x = push(x, dx);
    y = push(y, dy);
}

void PlayerDevices::take(const WindowInput& input) {
    mouse.move(input.mouse_dx, input.mouse_dy);
    mouse_left = input.held;
    mouse_right = input.right_held;
}

DeviceInput PlayerDevices::state(std::function<bool(int)> key_down) const {
    return {std::move(key_down), mouse, mouse_left, mouse_right, {}, {}, tuning};
}

float control_value(const DeviceInput& input, const ControlBindings& bindings, DriveControl control) {
    return held_control(input, bindings, control).value;
}

DriverKeys driver_keys(const DeviceInput& input, const ControlBindings* bindings) {
    const auto held = [&](DriveControl control, int arrow, int letter) {
        if (bindings != nullptr) return held_control(input, *bindings, control);
        return input.key_down(arrow) || input.key_down(letter) ? Held{true, 1.0f} : Held{};
    };
    const auto merge = [](const Held& own, float pad_value, bool& down, float& value) {
        down = own.down || pad_value > 0.0f;
        value = own.down ? own.value : pad_value;
    };
    const PadButtons pad = bindings != nullptr && bindings->device >= kFirstJoystick ? PadButtons{} : input.pad;
    DriverKeys driver;
    merge(held(DriveControl::kAccelerate, re::kVkUp, 'W'), pad.accelerate_value, driver.accelerate,
          driver.accelerate_value);
    merge(held(DriveControl::kBrake, re::kVkDown, 'S'), pad.brake_value, driver.brake, driver.brake_value);
    merge(held(DriveControl::kTurnLeft, re::kVkLeft, 'A'), pad.left_value, driver.left, driver.left_value);
    merge(held(DriveControl::kTurnRight, re::kVkRight, 'D'), pad.right_value, driver.right, driver.right_value);
    // Vehicle::OnInput (0x0041e7f0) fires at exactly 1, so an axis has to be at its end
    driver.fire = held(DriveControl::kFire, re::kVkSpace, re::kVkSpace).value == 1.0f || pad.fire;
    return driver;
}

}  // namespace funk::sim
