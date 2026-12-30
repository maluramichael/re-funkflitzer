#pragma once
// The cheat words of the original (Cheats::Type 0x00427b90, src/sim/cheats.cpp): typing one switches it on, typing it
// again off. A race and the upgrade shop each have their own, empty when they begin. What each does: docs/original.md.
#include <array>
#include <cstddef>
#include <string>

namespace funk {

struct Cheats {
    bool money = false;
    bool win = false;
    bool bouncy = false;
    bool sticky = false;
    bool slippery = false;
    bool turbo = false;
    bool war = false;
    bool ghost = false;
    bool hitme = false;
    bool moon = false;
    bool heavy = false;

    // What a finished word asks for: the line on the screen and the sound.
    struct Toggle {
        std::string message;  // "WIN aktiviert"; empty: no word is complete
        int sound = 0;
    };

    // One entry of WindowInput::keys: the character `ch` it types, or the virtual key `vk` alone. A key that types no
    // character starts the words over, as in the original.
    Toggle key(int vk, int ch);

    // ScaleGravity (inline in physics.cpp, weapons.cpp and particles.cpp): MOON halves the gravity, HEAVY doubles it.
    // Both factors are exact, so it does not matter which of these values the original keeps in a register.
    float scaled(float gravity) const;

private:
    std::array<std::size_t, 11> typed_{};  // g_cheatCount: how much of each word is typed
};

// MONEY and WIN work only for a player of this name (0x004228c0, 0x004318d0).
bool may_cheat(const std::string& player_name);

}  // namespace funk
