// The game pads and joysticks of the SDL program (Mac, Linux), with virtual devices of SDL: what they press in the
// menus and how they drive.
#include <SDL.h>

#include <cmath>
#include <cstdlib>
#include <vector>

#include "re/sdl/window.h"
#include "re/test.h"
#include "re/vk.h"
#include "sdl_gamepad.h"
#include "sdl_joystick.h"
#include "sim/driver_input.h"

using re::test::check;

namespace {

// A controller or joystick that exists only inside this process.
class VirtualPad {
public:
    VirtualPad(SDL_JoystickType type, int axes, int buttons, int hats)
        : device_(SDL_JoystickAttachVirtual(type, axes, buttons, hats)),
          id_(device_ < 0 ? -1 : SDL_JoystickGetDeviceInstanceID(device_)),
          joystick_(device_ < 0 ? nullptr : SDL_JoystickOpen(device_)) {}
    VirtualPad() : VirtualPad(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0) {
        // a trigger at rest is the low end of its axis
        axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
        axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
    }
    ~VirtualPad() { detach(); }
    VirtualPad(const VirtualPad&) = delete;
    VirtualPad& operator=(const VirtualPad&) = delete;

    bool ok() const { return joystick_ != nullptr; }
    void axis(int index, int value) { SDL_JoystickSetVirtualAxis(joystick_, index, static_cast<Sint16>(value)); }
    void button(int index, bool down) { SDL_JoystickSetVirtualButton(joystick_, index, down ? 1 : 0); }
    void press(int index) { SDL_JoystickSetVirtualButton(joystick_, index, 1); }
    void hat(Uint8 value) { SDL_JoystickSetVirtualHat(joystick_, 0, value); }
    void detach() {
        if (joystick_ == nullptr) return;
        SDL_JoystickClose(joystick_);
        joystick_ = nullptr;
        for (int i = 0; i < SDL_NumJoysticks(); ++i) {
            if (SDL_JoystickGetDeviceInstanceID(i) == id_) SDL_JoystickDetachVirtual(i);
        }
    }

private:
    int device_;
    SDL_JoystickID id_;
    SDL_Joystick* joystick_;
};

bool near(float value, float wanted) {
    return std::fabs(value - wanted) < 0.02f;
}

}  // namespace

RE_TEST(sdl_pad_axes_in_xinput_numbers) {
    check(funk::xinput_trigger(0) == 0 && funk::xinput_trigger(32767) == 255, "a trigger from 0 to 255");
    check(funk::xinput_stick_y(32767) == -32767 && funk::xinput_stick_y(-32768) == 32767, "the stick, up is positive");
}

RE_TEST(sdl_pads_drive_and_work_the_menus) {
    setenv("FUNKFLITZER_BACKGROUND", "1", 1);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");  // the window of the test never has the focus
    re::sdl::Window window("pad", 320, 240, nullptr, "FUNKFLITZER_BACKGROUND");
    funk::SdlGamepad pads(true);
    window.pump_messages();
    // real pads of this computer come first
    std::size_t first = 0;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) first += SDL_IsGameController(i) ? 1 : 0;
    check(!pads.state(first).accelerate, "no pad: nothing held");

    VirtualPad one;  // connected while the program runs
    check(one.ok(), "a virtual controller");
    window.pump_messages();
    funk::PadButtons held = pads.state(first);
    check(held.accelerate_value == 0.0f && held.brake_value == 0.0f && held.left_value == 0.0f &&
              held.right_value == 0.0f && !held.fire && !held.confirm && !held.back,
          "a pad at rest");

    one.axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0);  // the middle of the axis: half pressed
    one.axis(SDL_CONTROLLER_AXIS_LEFTX, -20308);    // halfway between the dead zone and the end
    one.button(SDL_CONTROLLER_BUTTON_X, true);
    window.pump_messages();
    funk::sim::DeviceInput devices;
    devices.key_down = [&window](int vk) { return window.key_down(vk); };
    devices.pad = pads.state(first);
    funk::sim::DriverKeys driver = funk::sim::driver_keys(devices, nullptr);
    check(driver.accelerate && near(driver.accelerate_value, 0.5f), "half the trigger, half the throttle");
    check(driver.left && near(driver.left_value, 0.5f) && !driver.right, "half the stick, half the steering");
    check(driver.fire && !driver.brake, "X fires, no brake");

    SDL_Event e = {};
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = SDLK_UP;
    SDL_PushEvent(&e);
    window.pump_messages();
    devices.pad = pads.state(first);
    driver = funk::sim::driver_keys(devices, nullptr);
    check(driver.accelerate_value == 1.0f && near(driver.left_value, 0.5f), "a held key counts fully next to the pad");

    one.axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
    one.axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767);
    one.axis(SDL_CONTROLLER_AXIS_LEFTX, 32767);
    one.button(SDL_CONTROLLER_BUTTON_X, false);
    window.pump_messages();
    held = pads.state(first);
    check(held.brake_value == 1.0f && held.right_value == 1.0f && held.left_value == 0.0f && !held.fire,
          "full brake to the right");

    one.axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
    one.axis(SDL_CONTROLLER_AXIS_LEFTX, 0);
    window.pump_messages();
    const funk::PadButtons rest = pads.state(first);
    const auto pressed = [&] {
        window.pump_messages();
        return funk::pad_menu_keys(rest, pads.state(first));
    };
    one.axis(SDL_CONTROLLER_AXIS_LEFTY, 32767);
    check(pressed() == std::vector<int>{re::kVkDown}, "the stick down");
    one.axis(SDL_CONTROLLER_AXIS_LEFTY, 0);
    one.button(SDL_CONTROLLER_BUTTON_DPAD_UP, true);
    check(pressed() == std::vector<int>{re::kVkUp}, "the pad up");
    one.button(SDL_CONTROLLER_BUTTON_DPAD_UP, false);
    one.button(SDL_CONTROLLER_BUTTON_A, true);
    check(pressed() == std::vector<int>{re::kVkReturn}, "A chooses");
    check(pads.menu_keys(window).empty(), "without the focus the pad presses nothing");
    one.button(SDL_CONTROLLER_BUTTON_A, false);
    one.button(SDL_CONTROLLER_BUTTON_B, true);
    check(pressed() == std::vector<int>{re::kVkEscape}, "B goes back");

    VirtualPad two;
    two.button(SDL_CONTROLLER_BUTTON_A, true);
    window.pump_messages();
    check(pads.state(first).back && pads.state(first + 1).accelerate, "a second pad for the second player");
    one.detach();
    window.pump_messages();
    check(pads.state(first).accelerate && !pads.state(first + 1).accelerate,
          "the first unplugged: the second moves up");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
}

RE_TEST(sdl_joysticks_give_the_values_of_the_original) {
    setenv("FUNKFLITZER_BACKGROUND", "1", 1);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    re::sdl::Window window("joystick", 320, 240, nullptr, "FUNKFLITZER_BACKGROUND");
    funk::SdlJoysticks joysticks(true);
    check(!joysticks.state(1000).present, "not that many joysticks");  // starts the joysticks of SDL
    window.pump_messages();
    const auto first = static_cast<std::size_t>(SDL_NumJoysticks());  // real ones of this computer come first
    check(!joysticks.state(first).present, "no joystick: not present");

    VirtualPad wheel(SDL_JOYSTICK_TYPE_WHEEL, 3, 10, 1);
    check(wheel.ok(), "a virtual wheel");
    wheel.axis(0, -32768);
    wheel.axis(2, 16384);
    wheel.press(2);
    wheel.press(9);
    wheel.hat(SDL_HAT_LEFT);
    window.pump_messages();
    funk::JoystickState state = joysticks.state(first);
    check(state.present && state.axis[0] == -1.0f && state.axis[1] == 0.0f && state.axis[2] == 0.5f, "its axes");
    check(state.axis[3] == 0.0f && state.axis[5] == 0.0f, "an axis it does not have is at rest");
    check(state.buttons == 4, "button3, the tenth button does not count");
    check(state.hat == 4, "the hat to the left");
    check(!joysticks.read(window, first).present, "nothing without the focus");

    const auto hat = [&](Uint8 value) {
        wheel.hat(value);
        window.pump_messages();
        return joysticks.state(first).hat;
    };
    check(hat(SDL_HAT_UP) == 1 && hat(SDL_HAT_RIGHT) == 2 && hat(SDL_HAT_DOWN) == 3 && hat(SDL_HAT_CENTERED) == 0,
          "the other directions");
    check(hat(SDL_HAT_LEFTUP) == 2, "up and left is right, as in the original");

    VirtualPad stick(SDL_JOYSTICK_TYPE_FLIGHT_STICK, 2, 1, 0);
    stick.axis(1, -32768);
    window.pump_messages();
    check(joysticks.state(first + 1).axis[1] == -1.0f, "a second joystick");
    wheel.detach();
    window.pump_messages();
    state = joysticks.state(first);
    check(state.present && state.axis[1] == -1.0f && state.hat == 0 && !joysticks.state(first + 1).present,
          "the first unplugged: the second moves up");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
}
