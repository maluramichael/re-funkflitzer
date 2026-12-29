// The input of the menus in the SDL program (Mac, Linux): clicks, keys and typed text pushed as SDL events arrive as
// the WindowInput the Windows program gets from its window messages.
#include <SDL.h>

#include <cstdlib>
#include <cstring>

#include "re/sdl/window.h"
#include "re/test.h"
#include "re/vk.h"
#include "sdl_input.h"

using re::test::check;

RE_TEST(sdl_clicks_keys_and_text_reach_the_menus) {
    setenv("FUNKFLITZER_BACKGROUND", "1", 1);
    re::sdl::Window window("input", 320, 240, nullptr, "FUNKFLITZER_BACKGROUND");
    funk::SdlInput input;
    window.pump_messages();
    input.take(window);

    SDL_Event e = {};
    e.type = SDL_MOUSEBUTTONDOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.clicks = 2;
    e.button.x = 10;
    e.button.y = 20;
    SDL_PushEvent(&e);
    e = {};
    e.type = SDL_TEXTINPUT;
    std::strcpy(e.text.text, "a\xC3\xA4");  // a, a with dots (UTF-8)
    input.handle(e);                        // pushing text crashes sdl2-compat
    e = {};
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = SDLK_ESCAPE;
    SDL_PushEvent(&e);
    e.key.keysym.sym = SDLK_RETURN;
    e.key.keysym.mod = KMOD_LALT;  // full screen, not for the menus
    SDL_PushEvent(&e);
    window.pump_messages();

    const funk::WindowInput in = input.take(window);
    check(in.pressed && in.double_click, "a double click");
    check(in.mouse_x >= 0 && in.mouse_y >= 0, "with a pointer");
    check(in.keys.size() == 3, "two characters and Escape: " + std::to_string(in.keys.size()));
    check(in.keys[0].ch == 'a' && in.keys[1].ch == 0xE4, "the typed characters");
    check(in.keys[2].vk == re::kVkEscape, "Escape");
    check(!input.take(window).pressed, "a press is taken once");
}
