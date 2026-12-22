#include "platform/pad.h"

#include <algorithm>
#include <cstdlib>

#include "re/vk.h"

namespace funk {

namespace {

// XINPUT_GAMEPAD_TRIGGER_THRESHOLD and XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE of xinput.h
constexpr int kTriggerFloor = 30, kDeadZone = 7849;

}  // namespace

PadButtons pad_buttons(const PadState& s) {
    constexpr int kTrigger = 255 / 3, kStick = 32767 / 3;
    PadButtons b;
    b.accelerate = (s.buttons & kPadA) || s.right_trigger > kTrigger;
    b.brake = (s.buttons & kPadB) || s.left_trigger > kTrigger;
    b.left = (s.buttons & kPadLeft) || s.stick_x < -kStick;
    b.right = (s.buttons & kPadRight) || s.stick_x > kStick;
    b.fire = (s.buttons & (kPadX | kPadShoulderRight)) != 0;
    b.up = (s.buttons & kPadUp) || s.stick_y > kStick;
    b.down = (s.buttons & kPadDown) || s.stick_y < -kStick;
    b.confirm = (s.buttons & kPadA) != 0;
    b.back = (s.buttons & kPadB) != 0;
    // analog: the thresholds of xinput.h (kTriggerFloor, kDeadZone)
    const auto trigger = [](int v) { return v > kTriggerFloor ? static_cast<float>(v) / 255.0f : 0.0f; };
    const auto stick = [](int v) {
        const int a = std::abs(v);
        return a <= kDeadZone
                   ? 0.0f
                   : std::min(1.0f, static_cast<float>(a - kDeadZone) / static_cast<float>(32767 - kDeadZone));
    };
    b.accelerate_value = (s.buttons & kPadA) ? 1.0f : trigger(s.right_trigger);
    b.brake_value = (s.buttons & kPadB) ? 1.0f : trigger(s.left_trigger);
    b.left_value = (s.buttons & kPadLeft) ? 1.0f : (s.stick_x < 0 ? stick(s.stick_x) : 0.0f);
    b.right_value = (s.buttons & kPadRight) ? 1.0f : (s.stick_x > 0 ? stick(s.stick_x) : 0.0f);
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
