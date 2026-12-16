#include "platform/gamepad.h"

#include <cstdint>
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

constexpr unsigned kPadLeft = 0x0004, kPadRight = 0x0008, kShoulderRight = 0x0200;
constexpr unsigned kA = 0x1000, kB = 0x2000, kX = 0x4000;

}  // namespace

PadButtons pad_buttons(const PadState& s) {
    constexpr int kTrigger = 255 / 3, kStick = 32767 / 3;
    PadButtons b;
    b.accelerate = (s.buttons & kA) || s.right_trigger > kTrigger;
    b.brake = (s.buttons & kB) || s.left_trigger > kTrigger;
    b.left = (s.buttons & kPadLeft) || s.stick_x < -kStick;
    b.right = (s.buttons & kPadRight) || s.stick_x > kStick;
    b.fire = (s.buttons & (kX | kShoulderRight)) != 0;
    return b;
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
        return pad_buttons(s);
    }
    return {};
}

}  // namespace funk
