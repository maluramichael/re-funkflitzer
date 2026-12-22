#pragma once
// The game pads of the Mac program through SDL2 (SDL_GameController), with the layout of platform/pad.h like the XInput
// pads on Windows. Pads can come and go at any time. They count only while the window has the focus and never in
// background mode.
#include <cstddef>
#include <vector>

#include "core/background.h"
#include "platform/pad.h"
#include "re/sdl/window.h"

struct _SDL_GameController;

namespace funk {

// The axes of an SDL controller in the numbers of XInput: SDL has triggers 0..32767 and the stick positive downwards.
int xinput_trigger(int sdl_value);
int xinput_stick_y(int sdl_value);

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
    void find_pads();
    bool enabled_;
    int joysticks_ = 0;  // SDL_NumJoysticks at the last search
    std::vector<_SDL_GameController*> pads_;
    PadButtons menu_before_;
};

}  // namespace funk
