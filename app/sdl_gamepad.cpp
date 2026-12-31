#include "sdl_gamepad.h"

#include <SDL.h>

#include <utility>

namespace funk {

namespace {

// Gamepads wants every event, and the event hook of the window has another user.
int forward_event(void* pads, SDL_Event* event) {
    static_cast<re::sdl::Gamepads*>(pads)->handle_event(event);
    return 0;
}

}  // namespace

SdlGamepad::SdlGamepad(bool enabled) {
    if (!enabled) return;
    pads_.emplace();
    SDL_AddEventWatch(forward_event, &*pads_);
}

SdlGamepad::~SdlGamepad() {
    if (pads_) SDL_DelEventWatch(forward_event, &*pads_);
}

PadButtons SdlGamepad::state(std::size_t index) {
    if (!pads_) return {};
    return pad_buttons(
        nth_pad([this](int seat) { return pads_->read(seat); }, re::sdl::Gamepads::kSeats, static_cast<int>(index)));
}

PadButtons SdlGamepad::read(const re::sdl::Window& window, std::size_t index) {
    const Uint32 flags = SDL_GetWindowFlags(static_cast<SDL_Window*>(window.native_handle()));
    return (flags & SDL_WINDOW_INPUT_FOCUS) != 0 ? state(index) : PadButtons{};
}

std::vector<int> SdlGamepad::menu_keys(const re::sdl::Window& window) {
    const PadButtons now = read(window, 0);
    return pad_menu_keys(std::exchange(menu_before_, now), now);
}

}  // namespace funk
