#include "sdl_gamepad.h"

#include <SDL.h>

#include <algorithm>
#include <utility>

#include "re/log.h"

namespace funk {

int xinput_trigger(int sdl_value) {
    return std::clamp(sdl_value, 0, 32767) * 255 / 32767;
}

int xinput_stick_y(int sdl_value) {
    return std::min(-sdl_value, 32767);
}

SdlGamepad::SdlGamepad(bool enabled) : enabled_(enabled) {
    if (enabled_ && SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) {
        re::log_line("no game pads: %s", SDL_GetError());
        enabled_ = false;
    }
}

SdlGamepad::~SdlGamepad() {
    for (SDL_GameController* pad : pads_) SDL_GameControllerClose(pad);
    if (enabled_) SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
}

// Drops the pads that are gone and opens new ones, only when something changed: this runs every frame.
void SdlGamepad::find_pads() {
    const auto gone = std::stable_partition(pads_.begin(), pads_.end(), [](SDL_GameController* pad) {
        return SDL_GameControllerGetAttached(pad) == SDL_TRUE;
    });
    const int joysticks = SDL_NumJoysticks();
    if (gone == pads_.end() && joysticks == joysticks_) return;
    joysticks_ = joysticks;
    std::for_each(gone, pads_.end(), SDL_GameControllerClose);
    pads_.erase(gone, pads_.end());
    for (int i = 0; i < joysticks; ++i) {
        if (!SDL_IsGameController(i) || SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i))) continue;
        SDL_GameController* pad = SDL_GameControllerOpen(i);
        if (pad == nullptr) {
            re::log_line("game pad %d: %s", i, SDL_GetError());
            continue;
        }
        pads_.push_back(pad);
        const char* name = SDL_GameControllerName(pad);
        re::log_line("game pad %zu: %s", pads_.size(), name != nullptr ? name : "without a name");
    }
}

PadButtons SdlGamepad::state(std::size_t index) {
    if (!enabled_) return {};
    find_pads();
    if (index >= pads_.size()) return {};
    SDL_GameController* pad = pads_[index];
    constexpr std::pair<SDL_GameControllerButton, PadBit> kButtons[] = {
        {SDL_CONTROLLER_BUTTON_DPAD_UP, kPadUp},
        {SDL_CONTROLLER_BUTTON_DPAD_DOWN, kPadDown},
        {SDL_CONTROLLER_BUTTON_DPAD_LEFT, kPadLeft},
        {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, kPadRight},
        {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, kPadShoulderRight},
        {SDL_CONTROLLER_BUTTON_A, kPadA},
        {SDL_CONTROLLER_BUTTON_B, kPadB},
        {SDL_CONTROLLER_BUTTON_X, kPadX},
    };
    PadState s;
    for (const auto& [button, bit] : kButtons) {
        if (SDL_GameControllerGetButton(pad, button)) s.buttons |= bit;
    }
    s.left_trigger = xinput_trigger(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT));
    s.right_trigger = xinput_trigger(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
    s.stick_x = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
    s.stick_y = xinput_stick_y(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY));
    return pad_buttons(s);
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
