#include "platform/gamepad.h"

#include <cstdint>
#include <initializer_list>
#include <utility>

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

}  // namespace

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

std::vector<int> Gamepad::menu_keys(HWND window) {
    const PadButtons now = read(window);
    return pad_menu_keys(std::exchange(menu_before_, now), now);
}

}  // namespace funk
