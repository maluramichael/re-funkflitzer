#include "platform/gamepad.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>

#include "core/background.h"

namespace funk {

namespace {

// XINPUT_STATE of xinput.h, which the XP toolset does not have
struct XState {
    DWORD packet;
    std::uint16_t buttons;
    std::uint8_t left_trigger;
    std::uint8_t right_trigger;
    std::int16_t thumb_lx, thumb_ly, thumb_rx, thumb_ry;
};

constexpr unsigned kPadUp = 0x0001, kPadDown = 0x0002, kPadLeft = 0x0004, kPadRight = 0x0008, kShoulderRight = 0x0200;
constexpr unsigned kA = 0x1000, kB = 0x2000, kX = 0x4000;
// XINPUT_GAMEPAD_TRIGGER_THRESHOLD and XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE of xinput.h
constexpr int kTriggerFloor = 30, kDeadZone = 7849;

}  // namespace

PadButtons pad_buttons(const PadState& s) {
    constexpr int kTrigger = 255 / 3, kStick = 32767 / 3;
    PadButtons b;
    b.accelerate = (s.buttons & kA) || s.right_trigger > kTrigger;
    b.brake = (s.buttons & kB) || s.left_trigger > kTrigger;
    b.left = (s.buttons & kPadLeft) || s.stick_x < -kStick;
    b.right = (s.buttons & kPadRight) || s.stick_x > kStick;
    b.fire = (s.buttons & (kX | kShoulderRight)) != 0;
    b.up = (s.buttons & kPadUp) || s.stick_y > kStick;
    b.down = (s.buttons & kPadDown) || s.stick_y < -kStick;
    b.confirm = (s.buttons & kA) != 0;
    b.back = (s.buttons & kB) != 0;
    // analog: the thresholds of xinput.h (kTriggerFloor, kDeadZone)
    const auto trigger = [](int v) { return v > kTriggerFloor ? static_cast<float>(v) / 255.0f : 0.0f; };
    const auto stick = [](int v) {
        const int a = std::abs(v);
        return a <= kDeadZone
                   ? 0.0f
                   : std::min(1.0f, static_cast<float>(a - kDeadZone) / static_cast<float>(32767 - kDeadZone));
    };
    b.accelerate_value = (s.buttons & kA) ? 1.0f : trigger(s.right_trigger);
    b.brake_value = (s.buttons & kB) ? 1.0f : trigger(s.left_trigger);
    b.left_value = (s.buttons & kPadLeft) ? 1.0f : (s.stick_x < 0 ? stick(s.stick_x) : 0.0f);
    b.right_value = (s.buttons & kPadRight) ? 1.0f : (s.stick_x > 0 ? stick(s.stick_x) : 0.0f);
    return b;
}

std::vector<int> pad_menu_keys(const PadButtons& before, const PadButtons& now) {
    std::vector<int> keys;
    const auto edge = [&keys](bool was, bool is, int vk) {
        if (is && !was) keys.push_back(vk);
    };
    edge(before.up, now.up, VK_UP);
    edge(before.down, now.down, VK_DOWN);
    edge(before.left, now.left, VK_LEFT);
    edge(before.right, now.right, VK_RIGHT);
    edge(before.confirm, now.confirm, VK_RETURN);
    edge(before.back, now.back, VK_ESCAPE);
    return keys;
}

Gamepad::Gamepad() {
    if (background_mode()) return;
    for (const wchar_t* name : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"}) {
        library_ = LoadLibraryW(name);
        if (library_) break;
    }
    if (library_) get_state_ = reinterpret_cast<GetState>(GetProcAddress(library_, "XInputGetState"));
}

Gamepad::~Gamepad() {
    if (library_) FreeLibrary(library_);
}

PadButtons Gamepad::read(HWND window, int index) const {
    if (!get_state_ || GetForegroundWindow() != window) return {};
    for (DWORD pad = 0; pad < 4; pad++) {
        XState x{};
        if (get_state_(pad, &x) != ERROR_SUCCESS || index-- > 0) continue;
        PadState s;
        s.buttons = x.buttons;
        s.left_trigger = x.left_trigger;
        s.right_trigger = x.right_trigger;
        s.stick_x = x.thumb_lx;
        s.stick_y = x.thumb_ly;
        return pad_buttons(s);
    }
    return {};
}

}  // namespace funk
