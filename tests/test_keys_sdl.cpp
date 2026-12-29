// The keys of the race in the SDL program (Mac, Linux): arrows and W A S D pushed as SDL events are held keys of
// re::sdl::Window. Background mode: the window is hidden and never gets the focus, events pushed from here are read all
// the same.
#include <SDL.h>

#include <cstdlib>

#include "re/sdl/window.h"
#include "re/test.h"
#include "re/vk.h"

using re::test::check;

namespace {

void push_key(SDL_Keycode key, bool down) {
    SDL_Event e = {};
    e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    e.key.state = down ? SDL_PRESSED : SDL_RELEASED;
    e.key.keysym.sym = key;
    SDL_PushEvent(&e);
}

}  // namespace

RE_TEST(sdl_keys_of_the_race_reach_the_window) {
    setenv("FUNKFLITZER_BACKGROUND", "1", 1);
    re::sdl::Window window("keys", 320, 240, nullptr, "FUNKFLITZER_BACKGROUND");
    check(window.background(), "background mode");

    const struct {
        SDL_Keycode sdl;
        int vk;
        const char* name;
    } keys[] = {{SDLK_UP, re::kVkUp, "up"},
                {SDLK_DOWN, re::kVkDown, "down"},
                {SDLK_LEFT, re::kVkLeft, "left"},
                {SDLK_RIGHT, re::kVkRight, "right"},
                {SDLK_w, 'W', "W"},
                {SDLK_a, 'A', "A"},
                {SDLK_s, 'S', "S"},
                {SDLK_d, 'D', "D"}};
    for (const auto& k : keys) {
        check(!window.key_down(k.vk), std::string(k.name) + " not held at the start");
        push_key(k.sdl, true);
        window.pump_messages();
        check(window.key_down(k.vk), std::string(k.name) + " held after key down");
        push_key(k.sdl, false);
        window.pump_messages();
        check(!window.key_down(k.vk), std::string(k.name) + " released after key up");
    }
}
