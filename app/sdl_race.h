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
#include "sdl_input.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
#include "world/track.h"

namespace funk {

// The race picture with the palette of the track, and over it what Vehicles::DrawStatus and DrawTime show.
Image race_frame(sim::RacePicture& picture, const Track& track, const HudFonts& fonts, const sim::RaceSim& sim);

// Runs the race in the window until it ends. With `keys` (a race of the menus) the humans drive with their bound keys,
// Escape leaves and the race returns two seconds after the finish. Without (the race of -track) the arrows or W A S D
// and Space drive and the race stays until the window is closed or `seconds` are over (0: no limit).
// Returns false if it was left before the finish.
bool drive_race(re::sdl::Window& window, sim::RaceSim& race, sim::RacePicture& picture, const Track& track,
                const HudFonts& fonts, audio::SoundSystem& sound, const std::array<KeyBindings, 2>* keys,
                double seconds);

// The races of the menus. What it is given must outlive it.
class SdlRaceRunner : public RaceRunner {
public:
    SdlRaceRunner(re::sdl::Window& window, SdlInput& input, audio::SoundSystem& sound, std::string game_dir,
                  bool autopilot)
        : window_(window), input_(input), sound_(sound), game_dir_(std::move(game_dir)), autopilot_(autopilot) {}

    RaceResult run(const RaceSetup& setup) override;

    const std::array<KeyBindings, 2>* keys = nullptr;  // of the session: what the controls page changes
    std::uint32_t seed = 0;                            // g_random at the start of the next race

private:
    re::sdl::Window& window_;
    SdlInput& input_;
    audio::SoundSystem& sound_;
    std::string game_dir_;
    bool autopilot_;
};

}  // namespace funk
