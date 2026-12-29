#pragma once
// The performance display of all games (anvil re/perf.h) in this one: its two settings and Ctrl+F11. The window draws
// it on the presented picture only (Presenter::set_overlay, re::sdl::Window::set_overlay).
#include <algorithm>
#include <functional>

#include "core/settings.h"
#include "platform/input.h"
#include "re/perf.h"

namespace funk {

class Performance {
public:
    // Never in pictures that get compared or published: unattended runs (-shot, -quit, background mode) and the
    // autopilot. Videos are drawn without a window and do not see it at all.
    Performance(bool unattended, bool autopilot) { display.set_allowed(!unattended && !autopilot); }

    void apply(const DisplaySettings& s) {
        display.set_level(s.performance);
        display.set_corner(s.performance_corner);
    }

    // Ctrl+F11 goes to the next level. The key press leaves the input: it ends no film and reaches no menu.
    void take_keys(WindowInput& input) {
        const auto used = [this](const WindowInput::Key& k) {
            if (!display.key(k.vk, k.ctrl)) return false;
            if (store) store(display.level());
            return true;
        };
        input.keys.erase(std::remove_if(input.keys.begin(), input.keys.end(), used), input.keys.end());
    }

    re::perf::Display display;
    std::function<void(re::perf::Level)> store;  // Ctrl+F11 changed the level: the program keeps it
};

}  // namespace funk
