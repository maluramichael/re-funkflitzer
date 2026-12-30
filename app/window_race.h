#pragma once
// The race of the menu flow in the window: the field of the RaceSetup on the simulation, the keys of control1.ini for
// the human car, the race picture scaled into the window. Returns when the race is over or the player leaves it.
#include <array>
#include <cstdint>
#include <string>

#include "audio/sound_system.h"
#include "data/controls.h"
#include "flow/race_setup.h"
#include "platform/gamepad.h"
#include "platform/presenter.h"
#include "platform/window.h"
#include "sim/driver_input.h"
#include "ui/internal_menu.h"
#include "ui/performance.h"

namespace funk {

class WindowRaceRunner : public RaceRunner {
public:
    // `autopilot`: the computer driver steers the human car (for unattended runs and videos).
    WindowRaceRunner(Window& window, Presenter& presenter, std::string game_dir, float zoom, bool autopilot);

    RaceResult run(const RaceSetup& setup) override;

    // Plays the sounds of the race when set; nullptr = a silent race.
    audio::SoundSystem* sound = nullptr;
    bool racing() const { return racing_; }  // inside run()
    // original mode: the 800 x 600 view of the original scaled to the window; else the view is the window
    // 1:1 at the zoom and shows more of the track
    bool original = false;
    // the pads, shared with the menus; nullptr: no pads (original mode)
    Gamepad* pad = nullptr;
    // the F10 menu; nullptr: none. It may change `zoom` and `controls` during a race.
    ui::InternalMenu* menu = nullptr;
    Performance* performance = nullptr;  // Ctrl+F11 in the race; the presenter draws it
    float zoom;

    // the random state at the start of the next race; the original takes it from the clock
    std::uint32_t seed;

    // the bindings of the human cars, player 1 and 2: control<n>.ini of the game until the menus set those of the
    // controls page
    std::array<ControlBindings, 2> controls;
    sim::MouseStick mouse;  // the menus move it too

private:
    bool racing_ = false;
    Window& window_;
    Presenter& presenter_;
    std::string game_dir_;
    bool autopilot_;
};

}  // namespace funk
