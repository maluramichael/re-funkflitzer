#include "platform/pad.h"

#include <algorithm>

#include "re/vk.h"

namespace funk {

namespace {

// XINPUT_GAMEPAD_TRIGGER_THRESHOLD of xinput.h
constexpr int kTriggerFloor = 30;

}  // namespace

PadButtons pad_buttons(const re::GamepadState& s) {
    constexpr int kTrigger = 255 / 3, kStick = 32767 / 3;
    PadButtons b;
    b.accelerate = (s.buttons & re::kPadA) || s.right_trigger > kTrigger;
    b.brake = (s.buttons & re::kPadB) || s.left_trigger > kTrigger;
    b.left = (s.buttons & re::kPadLeft) || s.left_x < -kStick;
    b.right = (s.buttons & re::kPadRight) || s.left_x > kStick;
    b.fire = (s.buttons & (re::kPadX | re::kPadRightShoulder)) != 0;
    b.up = (s.buttons & re::kPadUp) || s.left_y > kStick;
    b.down = (s.buttons & re::kPadDown) || s.left_y < -kStick;
    b.confirm = (s.buttons & re::kPadA) != 0;
    b.back = (s.buttons & re::kPadB) != 0;
    // analog: the thresholds of xinput.h (kTriggerFloor, the dead zone of re::stick)
    const auto trigger = [](int v) { return v > kTriggerFloor ? static_cast<float>(v) / 255.0f : 0.0f; };
    const float x = re::stick(s.left_x);
    b.accelerate_value = (s.buttons & re::kPadA) ? 1.0f : trigger(s.right_trigger);
    b.brake_value = (s.buttons & re::kPadB) ? 1.0f : trigger(s.left_trigger);
    b.left_value = (s.buttons & re::kPadLeft) ? 1.0f : std::max(0.0f, -x);
    b.right_value = (s.buttons & re::kPadRight) ? 1.0f : std::max(0.0f, x);
    return b;
}

std::vector<int> pad_menu_keys(const PadButtons& before, const PadButtons& now) {
    std::vector<int> keys;
    const auto edge = [&keys](bool was, bool is, int vk) {
        if (is && !was) keys.push_back(vk);
    };
    edge(before.up, now.up, re::kVkUp);
    edge(before.down, now.down, re::kVkDown);
    edge(before.left, now.left, re::kVkLeft);
    edge(before.right, now.right, re::kVkRight);
    edge(before.confirm, now.confirm, re::kVkReturn);
    edge(before.back, now.back, re::kVkEscape);
    return keys;
}

}  // namespace funk
