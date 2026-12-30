// The game pads of the SDL program (Mac, Linux), with virtual controllers of SDL: what they press in the menus and how
// they drive.
#include <SDL.h>

#include <cmath>
#include <cstdlib>
#include <vector>

#include "re/sdl/window.h"
#include "re/test.h"
#include "re/vk.h"
#include "sdl_gamepad.h"
#include "sim/driver_input.h"

using re::test::check;

namespace {

// A controller that exists only inside this process.
class VirtualPad {
public:
    VirtualPad()
        : device_(SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX,
                                            SDL_CONTROLLER_BUTTON_MAX, 0)),
          id_(device_ < 0 ? -1 : SDL_JoystickGetDeviceInstanceID(device_)),
          joystick_(device_ < 0 ? nullptr : SDL_JoystickOpen(device_)) {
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
