#pragma once
// The race in a window, the same on every system: the logic steps of the original every 16 ms, a picture of them with
// the status text, the sounds, the F10 menu. What belongs to the system (window, pads, showing a picture) is behind
// RaceWindow. No system header.
#include <array>
#include <chrono>
#include <functional>
#include <vector>

#include "audio/sound_system.h"
#include "data/bitmap.h"
#include "data/controls.h"
#include "flow/session.h"
#include "gfx/hud.h"
#include "gfx/view.h"
#include "platform/input.h"
#include "platform/pad.h"
#include "sim/driver_input.h"
#include "sim/race_intro.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
#include "ui/internal_menu.h"
#include "ui/performance.h"
#include "world/track.h"

namespace funk {

// What the loop needs from the window of the system.
class RaceWindow {
public:
    RaceWindow() = default;
    virtual ~RaceWindow() = default;
    RaceWindow(const RaceWindow&) = delete;
    RaceWindow& operator=(const RaceWindow&) = delete;
    RaceWindow(RaceWindow&&) = delete;
    RaceWindow& operator=(RaceWindow&&) = delete;

    virtual bool pump() = 0;  // false: the window was closed
    virtual WindowInput take_input() = 0;
    virtual bool key_down(int vk) const = 0;
    virtual int width() const = 0;  // client pixels, 0 while the window has no size
    virtual int height() const = 0;
    virtual PadButtons pad(int seat) = 0;           // PadButtons{} without pads
    virtual JoystickState joystick(int index) = 0;  // Joystick1 is 0
    virtual std::vector<int> pad_menu_keys() = 0;   // what the first pad pressed since the last call
    // Shows the 8 bit race picture; `open_menu` is the F10 menu to draw over it, nullptr when it is shut. false:
    // nothing reached the window.
    virtual bool show(const IndexedImage& frame, const Palette& palette, const RaceView& view,
                      ui::InternalMenu* open_menu) = 0;
    virtual void wait(bool drawn, bool paused) = 0;  // the sleep between two passes
};

struct RaceLoopOptions {
    // The bindings of the humans and the mouse, which the loop moves. nullptr: the race of -track, the arrows or
    // W A S D drive, Escape and the pause key do nothing and the race stays after the finish.
    sim::PlayerDevices* devices = nullptr;
    sim::RaceIntro* intro = nullptr;      // the loading screen before the race, nullptr: the race starts at once
    std::vector<int> pause_keys{'P'};     // load_pause_keys
    ui::InternalMenu* menu = nullptr;     // the F10 menu, the race stands still while it is open
    Performance* performance = nullptr;   // gets Ctrl+F11
    audio::SoundSystem* sound = nullptr;  // nullptr: silent
    // The zoom setting, read for every picture, the F10 menu changes it. nullptr: original mode, the original's
    // 800 x 600 and only the pictures of the logic steps.
    const float* zoom = nullptr;
    const HudFonts* fonts = nullptr;  // nullptr: no texts
    bool names = true;                // the names next to the cars (RaceSetup::show_names)
    double seconds = 0;               // end after that time, 0: no limit
    bool draw_every_pass = false;     // the Windows race draws every pass, the SDL race only a new picture
    std::function<std::chrono::steady_clock::time_point()> clock = [] { return std::chrono::steady_clock::now(); };
};

// What the menus see of the devices: the held keys and how far the controls are held. All of it must outlive the
// session.
void connect_devices(Session& session, const sim::PlayerDevices& devices, std::function<bool(int)> key_down,
                     std::function<JoystickState(int)> joystick);

// The loading screen of a race of the menus. false: its pictures are missing, the race starts without it.
bool load_intro(const RaceSetup& setup, const sim::RaceSim& race, const std::string& game_dir, sim::RaceIntro& intro);

// Runs the race until it is over (with `devices` two seconds longer, the finish stays on screen) or left: the
// question after Escape, the closed window, the teleporter of the F10 menu, the end of `seconds`. true: it reached the
// finish, however it ended.
// A demo (RaceSim::is_demo) knows no pause, question or F10 menu: any key or button leaves it, and it closes as soon as
// it is over.
bool run_race_loop(RaceWindow& window, sim::RaceSim& race, sim::RacePicture& picture, const Track& track,
                   const RaceLoopOptions& options);

}  // namespace funk
