#include "window_race.h"

#include <windows.h>
#include <mmsystem.h>

#include <chrono>
#include <utility>
#include <vector>

#include "gfx/hud.h"
#include "gfx/view.h"
#include "platform/joystick.h"
#include "race_loop.h"
#include "re/log.h"
#include "re/win32/gamepad.h"
#include "sim/race_picture.h"
#include "sim/race_runner.h"
#include "sim/race_sim.h"
#include "world/track.h"

namespace funk {

PadButtons Win32Pads::read(HWND window, int index) {
    const auto seat_state = [window](int seat) {
        return re::win32::read_gamepad(seat, window, "FUNKFLITZER_BACKGROUND");
    };
    return pad_buttons(nth_pad(seat_state, 4, index));  // XInput has four seats
}

std::vector<int> Win32Pads::menu_keys(HWND window) {
    const PadButtons now = read(window, 0);
    return pad_menu_keys(std::exchange(menu_before_, now), now);
}

namespace {

// The window, the presenter, the joysticks and the pads for run_race_loop. What it is given must outlive it.
class Win32RaceWindow : public RaceWindow {
public:
    // `pad` nullptr: no pads (original mode).
    Win32RaceWindow(Window& window, Presenter& presenter, Win32Pads* pad)
        : window_(window), presenter_(presenter), pad_(pad) {
        timeBeginPeriod(1);  // the Sleep(1) of wait must not take a whole 15.6 ms timer tick
    }
    ~Win32RaceWindow() override { timeEndPeriod(1); }
    Win32RaceWindow(const Win32RaceWindow&) = delete;
    Win32RaceWindow& operator=(const Win32RaceWindow&) = delete;
    Win32RaceWindow(Win32RaceWindow&&) = delete;
    Win32RaceWindow& operator=(Win32RaceWindow&&) = delete;

    bool pump() override { return window_.pump_messages(); }
    WindowInput take_input() override { return window_.take_input(); }
    bool key_down(int vk) const override { return window_.key_down(vk); }
    int width() const override { return window_.width(); }
    int height() const override { return window_.height(); }
    PadButtons pad(int seat) override {
        return pad_ != nullptr ? Win32Pads::read(window_.handle(), seat) : PadButtons{};
    }
    // also in original mode, the original reads them too, and like it only in the foreground
    JoystickState joystick(int index) override {
        return GetForegroundWindow() == window_.handle() ? read_joystick(index) : JoystickState{};
    }
    std::vector<int> pad_menu_keys() override {
        return pad_ != nullptr ? pad_->menu_keys(window_.handle()) : std::vector<int>{};
    }
    bool show(const IndexedImage& frame, const Palette& palette, const RaceView& view,
              ui::InternalMenu* open_menu) override {
        ++pictures_;
        const int w = width(), h = height();
        if (w <= 0 || h <= 0) return false;
        if (open_menu == nullptr)
            return presenter_.draw_view(frame, palette, w, h, frame.width / 2, frame.height / 2, view.scale);
        Image still = enlarge_view(frame.pixels, view, palette, w, h);
        open_menu->draw(still);
        return presenter_.draw(still);
    }
    void wait(bool drawn, bool paused) override { Sleep(drawn && !paused ? 1 : 15); }

    long long pictures() const { return pictures_; }

private:
    Window& window_;
    Presenter& presenter_;
    Win32Pads* pad_;
    long long pictures_ = 0;
};

// The flag is set as long as this lives.
struct Racing {
    bool& flag;
    explicit Racing(bool& f) : flag(f) { flag = true; }
    ~Racing() { flag = false; }
    Racing(const Racing&) = delete;
    Racing& operator=(const Racing&) = delete;
};

void log_result(const sim::RaceSim& race, const RaceResult& result) {
    for (const RacerResult& r : result.order) {
        const sim::Vehicle& v = race.vehicles[static_cast<std::size_t>(r.entry)];
        re::log_line("race over: %s place %d time %u laps %d", v.view_name.c_str(), v.view_rank, r.time, r.laps_done);
    }
}

}  // namespace

WindowRaceRunner::WindowRaceRunner(Window& window, Presenter& presenter, std::string game_dir, float zoom,
                                   bool autopilot)
    : seed(GetTickCount()),
      zoom(zoom),
      window_(window),
      presenter_(presenter),
      game_dir_(std::move(game_dir)),
      autopilot_(autopilot) {
    // after game_dir_, which is declared later
    devices.bindings = {load_player_controls(game_dir_, "", 1), load_player_controls(game_dir_, "", 2)};
}

RaceResult WindowRaceRunner::run(const RaceSetup& setup) {
    const Racing racing(racing_);
    RaceResult result;
    std::string error;
    Track track;
    const sim::SimOptions options = sim::options_for(setup, game_dir_, seed, autopilot_);
    sim::RaceSim race;
    if (!load_track(game_dir_ + "/Data", setup.track, track, error) || !race.load(options, error)) {
        re::log_line("race %s: %s", setup.track.c_str(), error.c_str());
        return result;
    }
    // the original's 800x600 around the car, enlarged to the window; original mode shows exactly that, with bars
    const RaceView view =
        window_view(window_.width(), window_.height(), track.backdrop.width, track.backdrop.height, zoom, original);
    // GammaOffset of game.ini: tenths of the slider per track
    apply_gamma(track.palette, setup.gamma + race.game_ini.get_int("GammaOffset", race.track_name, 0) * 10);
    sim::RacePicture picture(race, track, game_dir_ + "/Data", view.width, view.height);
    picture.show_map = setup.show_map;
    picture.flip_view = setup.flip_view;
    picture.show_ambient(setup.ambient);
    picture.settle();
    if (sound) sound->begin_race(setup.track, race.game_ini.get_int(race.track_name, "MusicID", 0));
    HudFonts fonts;
    const bool hud = fonts.load(game_dir_ + "/Data", error);  // without the fonts the race has only the picture
    if (!hud) re::log_line("race %s: no text: %s", setup.track.c_str(), error.c_str());
    re::log_line("race %s: %zu cars, %d laps, view %dx%d", setup.track.c_str(), race.vehicles.size(), race.race.laps,
                 view.width, view.height);

    Win32RaceWindow race_window(window_, presenter_, pad);
    RaceLoopOptions loop;
    loop.devices = &devices;
    loop.pause_keys = load_pause_keys(game_dir_);
    loop.menu = menu;
    loop.performance = performance;
    loop.sound = sound;
    sim::RaceIntro intro;
    if (load_intro(setup, race, game_dir_, intro)) loop.intro = &intro;
    loop.zoom = original ? nullptr : &zoom;
    loop.fonts = hud ? &fonts : nullptr;
    loop.names = setup.show_names;
    loop.draw_every_pass = true;
    using Clock = std::chrono::steady_clock;
    const Clock::time_point start = Clock::now();
    const bool finished = run_race_loop(race_window, race, picture, track, loop);
    if (sound) sound->end_race(false);
    re::log_line("race %s: %lld pictures in %.1f s", setup.track.c_str(), race_window.pictures(),
                 std::chrono::duration<double>(Clock::now() - start).count());
    window_.take_input();                       // the keys of the race are not for the menus
    if (pad) pad->menu_keys(window_.handle());  // nor is a button still held at the finish

    result = sim::result_of(race, finished);
    log_result(race, result);
    seed = GetTickCount();
    return result;
}

}  // namespace funk
