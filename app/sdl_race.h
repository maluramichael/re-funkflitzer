#pragma once
// The race in the SDL window: what run_race_loop needs from it. Both ways into a race use it: the menus (SdlRaceRunner)
// and -track (main_sdl.cpp).
#include <cstdint>
#include <string>
#include <vector>

#include "audio/sound_system.h"
#include "flow/race_setup.h"
#include "gfx/hud.h"
#include "gfx/image.h"
#include "race_loop.h"
#include "re/sdl/window.h"
#include "sdl_gamepad.h"
#include "sdl_input.h"
#include "sdl_joystick.h"
#include "sim/driver_input.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
#include "ui/internal_menu.h"
#include "ui/performance.h"
#include "world/track.h"

namespace funk {

// The race picture of -shot with the palette of the track, and over it what Vehicles::DrawStatus and DrawTime show.
// `names`: also the names next to the cars (RaceSetup::show_names). `fonts` nullptr: no text at all.
Image race_frame(sim::RacePicture& picture, const Track& track, const HudFonts* fonts, const sim::RaceSim& sim,
                 bool names);

// The SDL window with its keys, joysticks and pads for run_race_loop. What it is given must outlive it.
class SdlRaceWindow : public RaceWindow {
public:
    // `input` nullptr: no pressed keys, so nothing for the F10 menu (-track). `pad` nullptr: no pads (original mode).
    // `performance` counts every picture shown, nullptr: no display.
    SdlRaceWindow(re::sdl::Window& window, SdlInput* input, SdlGamepad* pad, Performance* performance)
        : window_(window), input_(input), pad_(pad), performance_(performance) {}

    bool pump() override { return window_.pump_messages(); }
    WindowInput take_input() override { return input_ != nullptr ? input_->take(window_) : WindowInput{}; }
    bool key_down(int vk) const override { return window_.key_down(vk); }
    int width() const override { return window_.width(); }
    int height() const override { return window_.height(); }
    PadButtons pad(int seat) override;
    // also in original mode, the original reads them too
    JoystickState joystick(int index) override { return joysticks_.read(window_, static_cast<std::size_t>(index)); }
    std::vector<int> pad_menu_keys() override;
    bool show(const IndexedImage& frame, const Palette& palette, const RaceView& view,
              ui::InternalMenu* open_menu) override;
    void wait(bool drawn, bool paused) override;

private:
    re::sdl::Window& window_;
    SdlInput* input_;
    SdlGamepad* pad_;
    SdlJoysticks joysticks_;
    Performance* performance_;
};

// The races of the menus. What it is given must outlive it.
class SdlRaceRunner : public RaceRunner {
public:
    SdlRaceRunner(re::sdl::Window& window, SdlInput& input, audio::SoundSystem& sound, std::string game_dir,
                  bool autopilot)
        : window_(window), input_(input), sound_(sound), game_dir_(std::move(game_dir)), autopilot_(autopilot) {}

    RaceResult run(const RaceSetup& setup) override;
    bool racing() const { return racing_; }  // inside run()

    sim::PlayerDevices devices;          // the bindings of the session: what the controls page changes
    SdlGamepad* pad = nullptr;           // nullptr: no pads (original mode)
    ui::InternalMenu* menu = nullptr;    // the F10 menu
    Performance* performance = nullptr;  // Ctrl+F11; the window draws it
    std::uint32_t seed = 0;              // g_random at the start of the next race
    float zoom = 1.0f;                   // of the race view; the F10 menu changes it during a race
    bool original = false;               // the original's 800 x 600, no zoom

private:
    re::sdl::Window& window_;
    SdlInput& input_;
    audio::SoundSystem& sound_;
    std::string game_dir_;
    bool autopilot_;
    bool racing_ = false;
};

}  // namespace funk
