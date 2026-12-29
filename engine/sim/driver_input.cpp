#include "sim/driver_input.h"

#include "re/vk.h"

namespace funk::sim {

DriverKeys driver_keys(const std::function<bool(int)>& key_down, const KeyBindings* keys, const PadButtons& pad) {
    const auto merge = [](bool key, float pad_value, bool& held, float& value) {
        held = key || pad_value > 0.0f;
        value = key ? 1.0f : pad_value;
    };
    const auto pressed = [&](std::vector<int> KeyBindings::* control, int arrow, int letter) {
        return keys != nullptr ? KeyBindings::down(keys->*control, key_down) : key_down(arrow) || key_down(letter);
    };
    DriverKeys driver;
    merge(pressed(&KeyBindings::accelerate, re::kVkUp, 'W'), pad.accelerate_value, driver.accelerate,
          driver.accelerate_value);
    merge(pressed(&KeyBindings::brake, re::kVkDown, 'S'), pad.brake_value, driver.brake, driver.brake_value);
    merge(pressed(&KeyBindings::turn_left, re::kVkLeft, 'A'), pad.left_value, driver.left, driver.left_value);
    merge(pressed(&KeyBindings::turn_right, re::kVkRight, 'D'), pad.right_value, driver.right, driver.right_value);
    driver.fire = (keys != nullptr ? KeyBindings::down(keys->fire, key_down) : key_down(re::kVkSpace)) || pad.fire;
    return driver;
}

}  // namespace funk::sim
