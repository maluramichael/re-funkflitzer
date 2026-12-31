// The layout of the game pad, the same for XInput and SDL, without a device.
#include <vector>

#include "platform/pad.h"
#include "re/test.h"
#include "re/vk.h"

using re::test::check;

// The layout of the gamepad: buttons, triggers and the stick past a third of their way.
RE_TEST(gamepad_layout) {
    re::GamepadState s;
    funk::PadButtons b = funk::pad_buttons(s);
    check(!b.accelerate && !b.brake && !b.left && !b.right && !b.fire, "a pad at rest");
    s.right_trigger = 200;
    s.left_x = -20000;
    s.buttons = 0x0200;
    b = funk::pad_buttons(s);
    check(b.accelerate && !b.brake && b.left && !b.right && b.fire, "trigger, stick left, shoulder");
    s = {};
    s.left_trigger = 80;  // less than a third
    s.left_x = 10000;
    s.buttons = 0x2000 | 0x0008;
    b = funk::pad_buttons(s);
    check(!b.accelerate && b.brake && b.right && !b.fire, "B brakes, the pad steers, a light touch does nothing");
    // in the menus: the stick down and A, once each when they go down
    re::GamepadState m;
    m.left_y = -30000;
    m.buttons = 0x1000;
    const funk::PadButtons pressed = funk::pad_buttons(m);
    const std::vector<int> keys = funk::pad_menu_keys(funk::PadButtons{}, pressed);
    check(keys == std::vector<int>{re::kVkDown, re::kVkReturn}, "down and Return");
    check(funk::pad_menu_keys(pressed, pressed).empty(), "held: nothing more");
    check(funk::pad_menu_keys(pressed, funk::PadButtons{}).empty(), "released: nothing");
    // analog for driving: half the trigger is half the throttle, the stick inside its dead zone nothing
    re::GamepadState a;
    a.right_trigger = 128;
    a.left_x = 5000;
    funk::PadButtons drive = funk::pad_buttons(a);
    check(drive.accelerate_value > 0.49f && drive.accelerate_value < 0.51f && drive.right_value == 0.0f,
          "half the trigger, the stick in its dead zone");
    a.left_x = -32768;
    a.buttons = 0x1000;
    drive = funk::pad_buttons(a);
    check(drive.left_value == 1.0f && drive.accelerate_value == 1.0f, "the stick all the way, A full throttle");
}
