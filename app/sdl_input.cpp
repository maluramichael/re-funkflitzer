#include "sdl_input.h"

#include <SDL.h>

#include <utility>

#include "re/sdl/keymap.h"
#include "ui/menu_flow.h"

namespace funk {

namespace {

// The characters of an SDL_TEXTINPUT (UTF-8) as WM_CHAR delivers them: one code per character from 0x20 on.
void add_text(const char* text, std::vector<WindowInput::Key>& keys) {
    for (const auto* p = reinterpret_cast<const unsigned char*>(text); *p != 0;) {
        const int lead = *p++;
        const int more = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : 0;
        int code = more == 0 ? lead : lead & (0x3F >> more);
        for (int i = 0; i < more && (*p & 0xC0) == 0x80; ++i) code = (code << 6) | (*p++ & 0x3F);
        if (code >= 0x20 && code != 0x7F) keys.push_back({0, code, false, false});
    }
}

}  // namespace

SdlInput::SdlInput() {
    SDL_StartTextInput();
    SDL_AddEventWatch(watch, this);
}

SdlInput::~SdlInput() {
    SDL_DelEventWatch(watch, this);
}

int SdlInput::watch(void* self, SDL_Event* e) {
    static_cast<SdlInput*>(self)->handle(*e);
    return 0;  // the result of a watch is ignored
}

void SdlInput::handle(const SDL_Event& event) {
    const SDL_Event* e = &event;
    WindowInput& input = input_;
    if (e->type == SDL_MOUSEBUTTONDOWN && e->button.button == SDL_BUTTON_LEFT) {
        input.pressed = true;
        input.double_click = e->button.clicks >= 2;
    } else if (e->type == SDL_MOUSEBUTTONDOWN && e->button.button == SDL_BUTTON_RIGHT) {
        input.right_pressed = true;
    } else if (e->type == SDL_KEYUP) {
        const int vk = re::sdl::vk_from_key(e->key.keysym.sym);
        if (vk != 0) input.released.push_back(vk);
    } else if (e->type == SDL_WINDOWEVENT) {
        if (e->window.event == SDL_WINDOWEVENT_MINIMIZED) minimized_ = true;
        if (e->window.event == SDL_WINDOWEVENT_RESTORED) minimized_ = false;
    } else if (e->type == SDL_TEXTINPUT) {
        add_text(e->text.text, input.keys);
    } else if (e->type == SDL_KEYDOWN) {
        const int mod = e->key.keysym.mod;
        const int vk = re::sdl::vk_from_key(e->key.keysym.sym);
        // Option or Command with Return switches full screen, the menus do not see it
        const bool full_screen = vk == re::kVkReturn && (mod & (KMOD_ALT | KMOD_GUI)) != 0;
        if (vk != 0 && !full_screen) input.keys.push_back({vk, 0, (mod & KMOD_SHIFT) != 0, (mod & KMOD_CTRL) != 0});
    }
}

WindowInput SdlInput::take(const re::sdl::Window& window) {
    WindowInput out = std::exchange(input_, WindowInput{});
    if (window.mouse_seen()) {
        out.mouse_x = window.mouse_x();
        out.mouse_y = window.mouse_y();
        if (pointer_seen_) {
            out.mouse_dx = out.mouse_x - last_x_;
            out.mouse_dy = out.mouse_y - last_y_;
        }
        pointer_seen_ = true;
        last_x_ = out.mouse_x;
        last_y_ = out.mouse_y;
    }
    out.held = window.mouse_left();
    out.right_held = window.mouse_right();
    out.focused = SDL_GetKeyboardFocus() != nullptr;
    out.minimized = minimized_;
    return out;
}

bool hold_close_request(const void* event, ui::MenuFlow& flow, bool racing) {
    const SDL_Event& e = *static_cast<const SDL_Event*>(event);
    const bool close = e.type == SDL_QUIT || (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_CLOSE);
    if (!close || racing || flow.quit()) return false;
    flow.ask_quit();
    return true;
}

}  // namespace funk
