#pragma once
// The joysticks and wheels of the SDL program (SDL_Joystick) in the numbers of the original, like platform/joystick.h
// on Windows. They can come and go at any time.
#include <cstddef>
#include <vector>

#include "core/background.h"
#include "platform/input.h"
#include "re/sdl/window.h"

struct _SDL_Joystick;

namespace funk {

class SdlJoysticks {
public:
    // Not `enabled`: there are never any joysticks.
    explicit SdlJoysticks(bool enabled = !background_mode()) : enabled_(enabled) {}
    ~SdlJoysticks();
    SdlJoysticks(const SdlJoysticks&) = delete;
    SdlJoysticks& operator=(const SdlJoysticks&) = delete;
    SdlJoysticks(SdlJoysticks&&) = delete;
    SdlJoysticks& operator=(SdlJoysticks&&) = delete;

    // The joystick `index` in the order they were connected (0 the first). The state is the one of the last
    // pump_messages of the window. The first call starts the joysticks of SDL.
    // assumption: the first six axes of SDL are x y z r u v of the original for common devices.
    JoystickState state(std::size_t index);
    // The same, not present while `window` does not have the focus.
    JoystickState read(const re::sdl::Window& window, std::size_t index);

private:
    void start();
    void find();
    bool enabled_;
    bool started_ = false;
    int count_ = 0;  // SDL_NumJoysticks at the last search
    std::vector<_SDL_Joystick*> open_;
};

}  // namespace funk
