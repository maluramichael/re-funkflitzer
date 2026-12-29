#pragma once
// The race in the SDL window: the logic steps of the original every 16 ms, the race picture with the status text, the
// sounds. Both ways into a race use it: the menus (SdlRaceRunner) and -track (main_sdl.cpp).
#include <array>
#include <cstdint>
#include <string>

#include "audio/sound_system.h"
#include "data/controls.h"
#include "flow/race_setup.h"
#include "gfx/hud.h"
#include "gfx/image.h"
#include "re/sdl/window.h"
#include "sdl_gamepad.h"
#include "sdl_input.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
#include "ui/internal_menu.h"
#include "ui/performance.h"
#include "world/track.h"

namespace funk {

// The race picture with the palette of the track, and over it what Vehicles::DrawStatus and DrawTime show.
Image race_frame(sim::RacePicture& picture, const Track& track, const HudFonts& fonts, const sim::RaceSim& sim);

// What one driver holds: the bound keys (nullptr: the arrows or W A S D and Space) and the pad. A held key counts
// fully, else the pad as far as it is pressed.
sim::DriverKeys driver_keys(const re::sdl::Window& window, const KeyBindings* keys, const PadButtons& pad);

// Runs the race in the window until it ends. With `keys` (a race of the menus) the humans drive with their bound keys,
// Escape leaves and the race returns two seconds after the finish. Without (the race of -track) the arrows or W A S D
// and Space drive and the race stays until the window is closed or `seconds` are over (0: no limit).
// The first pad drives with player 1, the second with player 2; `pad` nullptr: no pads (original mode).
// `menu` is the F10 menu with the input it reads from, nullptr: none.
// `performance` gets every picture and Ctrl+F11, nullptr: no display.
// `zoom` is the zoom setting, read for every picture, the F10 menu changes it; nullptr: original mode, the original's
// 800 x 600 and only the pictures of the logic steps.
// Returns false if it was left before the finish.
bool drive_race(re::sdl::Window& window, sim::RaceSim& race, sim::RacePicture& picture, const Track& track,
                const HudFonts& fonts, audio::SoundSystem& sound, const std::array<KeyBindings, 2>* keys,
                SdlGamepad* pad, double seconds, ui::InternalMenu* menu = nullptr, SdlInput* input = nullptr,
                Performance* performance = nullptr, const float* zoom = nullptr);

// The races of the menus. What it is given must outlive it.
class SdlRaceRunner : public RaceRunner {
public:
    SdlRaceRunner(re::sdl::Window& window, SdlInput& input, audio::SoundSystem& sound, std::string game_dir,
                  bool autopilot)
        : window_(window), input_(input), sound_(sound), game_dir_(std::move(game_dir)), autopilot_(autopilot) {}

    RaceResult run(const RaceSetup& setup) override;

    const std::array<KeyBindings, 2>* keys = nullptr;  // of the session: what the controls page changes
    SdlGamepad* pad = nullptr;                         // nullptr: no pads (original mode)
    ui::InternalMenu* menu = nullptr;                  // the F10 menu
    Performance* performance = nullptr;                // Ctrl+F11; the window draws it
    std::uint32_t seed = 0;                            // g_random at the start of the next race
    float zoom = 1.0f;                                 // of the race view; the F10 menu changes it during a race
    bool original = false;                             // the original's 800 x 600, no zoom

private:
    re::sdl::Window& window_;
    SdlInput& input_;
    audio::SoundSystem& sound_;
    std::string game_dir_;
    bool autopilot_;
};

}  // namespace funk
