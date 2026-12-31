#pragma once
// The game pads of the SDL program (Mac, Linux), read by anvil, with the layout of platform/pad.h like the XInput pads
// on Windows. Pads can come and go at any time. They count only while the window has the focus and never in background
// mode.
#include <cstddef>
#include <optional>
#include <vector>

#include "core/background.h"
#include "platform/pad.h"
#include "re/sdl/gamepad.h"
#include "re/sdl/window.h"

namespace funk {

class SdlGamepad {
public:
    // Not `enabled`: there are never any pads.
    explicit SdlGamepad(bool enabled = !background_mode());
    ~SdlGamepad();
    SdlGamepad(const SdlGamepad&) = delete;
    SdlGamepad& operator=(const SdlGamepad&) = delete;
    SdlGamepad(SdlGamepad&&) = delete;
    SdlGamepad& operator=(SdlGamepad&&) = delete;

    // The pad `index` in the order they were connected (0 the first), all false if there is none. The state is the one
    // of the last pump_messages of the window.
    PadButtons state(std::size_t index);
    // The same, all false while `window` does not have the focus.
    PadButtons read(const re::sdl::Window& window, std::size_t index);
    // The menu keys the first pad pressed since the last call (pad_menu_keys).
    std::vector<int> menu_keys(const re::sdl::Window& window);

private:
    std::optional<re::sdl::Gamepads> pads_;  // empty: not enabled
    PadButtons menu_before_;
};

}  // namespace funk
