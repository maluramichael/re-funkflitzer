#include "sdl_joystick.h"

#include <SDL.h>

#include <algorithm>

#include "re/log.h"

namespace funk {

namespace {

// The hat as the angle DirectInput gives, in hundredths of degrees.
unsigned hat_angle(Uint8 hat) {
    switch (hat) {
        case SDL_HAT_UP:
            return 0;
        case SDL_HAT_RIGHTUP:
            return 4500;
        case SDL_HAT_RIGHT:
            return 9000;
        case SDL_HAT_RIGHTDOWN:
            return 13500;
        case SDL_HAT_DOWN:
            return 18000;
        case SDL_HAT_LEFTDOWN:
            return 22500;
        case SDL_HAT_LEFT:
            return 27000;
        case SDL_HAT_LEFTUP:
            return 31500;
        default:
            return 0xffff;
    }
}

}  // namespace

SdlJoysticks::~SdlJoysticks() {
    for (SDL_Joystick* joystick : open_) SDL_JoystickClose(joystick);
    if (started_) SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
}

void SdlJoysticks::start() {
    if (!enabled_ || started_) return;
    started_ = SDL_InitSubSystem(SDL_INIT_JOYSTICK) == 0;
    enabled_ = started_;
    if (!started_) re::log_line("no joysticks: %s", SDL_GetError());
}

// Drops the joysticks that are gone and opens new ones, only when something changed: this runs every frame.
void SdlJoysticks::find() {
    const auto gone = std::stable_partition(open_.begin(), open_.end(), [](SDL_Joystick* joystick) {
        return SDL_JoystickGetAttached(joystick) == SDL_TRUE;
    });
    const int count = SDL_NumJoysticks();
    if (gone == open_.end() && count == count_) return;
    count_ = count;
    std::for_each(gone, open_.end(), SDL_JoystickClose);
    open_.erase(gone, open_.end());
    for (int i = 0; i < count; ++i) {
        SDL_Joystick* joystick = SDL_JoystickOpen(i);
        if (joystick == nullptr) {
            re::log_line("joystick %d: %s", i, SDL_GetError());
            continue;
        }
        if (std::find(open_.begin(), open_.end(), joystick) != open_.end()) {
            SDL_JoystickClose(joystick);  // SDL counts how often one is open
            continue;
        }
        open_.push_back(joystick);
        const char* name = SDL_JoystickName(joystick);
        re::log_line("joystick %zu: %s", open_.size(), name != nullptr ? name : "without a name");
    }
}

JoystickState SdlJoysticks::state(std::size_t index) {
    start();
    if (!enabled_) return {};
    find();
    if (index >= open_.size()) return {};
    SDL_Joystick* joystick = open_[index];
    JoystickState state;
    state.present = true;
    const int axes = std::min(SDL_JoystickNumAxes(joystick), static_cast<int>(state.axis.size()));
    for (int i = 0; i < axes; ++i)
        state.axis[static_cast<std::size_t>(i)] = joystick_axis(SDL_JoystickGetAxis(joystick, i));
    if (SDL_JoystickNumHats(joystick) > 0) state.hat = joystick_hat(hat_angle(SDL_JoystickGetHat(joystick, 0)));
    const int buttons = std::min(SDL_JoystickNumButtons(joystick), 8);
    for (int i = 0; i < buttons; ++i) {
        if (SDL_JoystickGetButton(joystick, i) != 0) state.buttons |= 1u << i;
    }
    return state;
}

JoystickState SdlJoysticks::read(const re::sdl::Window& window, std::size_t index) {
    const Uint32 flags = SDL_GetWindowFlags(static_cast<SDL_Window*>(window.native_handle()));
    return (flags & SDL_WINDOW_INPUT_FOCUS) != 0 ? state(index) : JoystickState{};
}

}  // namespace funk
