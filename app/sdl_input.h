#pragma once
// The SDL events as the WindowInput of the menus. anvil's window keeps the held keys and buttons and the pointer;
// presses, double clicks, pressed and released keys and typed text are events only, so an event watch collects them
// while the window pumps.
#include "platform/input.h"
#include "re/sdl/window.h"

union SDL_Event;

namespace funk {

class SdlInput {
public:
    SdlInput();
    ~SdlInput();
    SdlInput(const SdlInput&) = delete;
    SdlInput& operator=(const SdlInput&) = delete;
    SdlInput(SdlInput&&) = delete;
    SdlInput& operator=(SdlInput&&) = delete;

    // What happened since the last call, with the pointer of the window now.
    WindowInput take(const re::sdl::Window& window);
    // One event, what the watch does. Public for text: Homebrew's SDL2 (sdl2-compat) crashes when a program pushes an
    // SDL_TEXTINPUT, so tests and -press hand it over here.
    void handle(const SDL_Event& event);

private:
    static int watch(void* self, SDL_Event* event);
    WindowInput input_;
    int last_x_ = 0;  // the pointer of the last take, for the movement
    int last_y_ = 0;
    bool pointer_seen_ = false;
};

}  // namespace funk
