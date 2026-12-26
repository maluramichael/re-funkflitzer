#include "window_race.h"

#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <chrono>
#include <utility>

#include "gfx/hud.h"
#include "gfx/view.h"
#include "re/log.h"
#include "sim/blend.h"
#include "sim/race_hud.h"
#include "sim/race_picture.h"
#include "sim/race_runner.h"
#include "sim/race_sim.h"
#include "world/track.h"

namespace funk {

WindowRaceRunner::WindowRaceRunner(Window& window, Presenter& presenter, std::string game_dir, float zoom,
                                   bool autopilot)
    : seed(GetTickCount()),
      zoom(zoom),
      window_(window),
      presenter_(presenter),
      game_dir_(std::move(game_dir)),
      autopilot_(autopilot) {
    // after game_dir_, which is declared later
    keys = {load_key_bindings_file(game_dir_ + "/control1.ini"), load_key_bindings_file(game_dir_ + "/control2.ini")};
}

RaceResult WindowRaceRunner::run(const RaceSetup& setup) {
    struct Racing {
        bool& flag;
        explicit Racing(bool& f) : flag(f) { flag = true; }
        ~Racing() { flag = false; }
    } racing(racing_);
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
    const auto view_of = [&](int w, int h) {
        if (w <= 0 || h <= 0) return RaceView{800, 600, 1.0f};
        if (original) return RaceView{800, 600, std::min(w / 800.0f, h / 600.0f)};
        return race_view(w, h, track.backdrop.width, track.backdrop.height, zoom);
    };
    RaceView view = view_of(window_.client_width(), window_.client_height());
    sim::RacePicture picture(race, track, game_dir_ + "/Data", view.width, view.height);
    picture.show_map = setup.show_map;
    picture.settle();
    if (sound) {
        race.sound.enabled = true;
        race.sound.loudness = [&picture](float x, float y, float z) { return picture.loudness(Vec3{x, y, z}); };
        race.sound.announcer_done = [this] { return sound->announcer_done(); };
        sound->begin_race(setup.track, race.game_ini.get_int(race.track_name, "MusicID", 0));
    }
    HudFonts fonts;
    const bool hud = fonts.load(game_dir_ + "/Data", error);  // without the fonts the race has only the picture
    if (!hud) re::log_line("race %s: no text: %s", setup.track.c_str(), error.c_str());
    IndexedImage frame;
    frame.width = picture.view_width;
    frame.height = picture.view_height;
    re::log_line("race %s: %zu cars, %d laps, view %dx%d", setup.track.c_str(), race.vehicles.size(), race.race.laps,
                 view.width, view.height);

    // the original runs a logic step every 16 ms and reads the keys once per frame before the steps. A picture in
    // between shows the poses between the last two steps, so a faster monitor sees motion (not with `original`).
    using Clock = std::chrono::steady_clock;
    constexpr std::chrono::microseconds kStep(16000);
    // Sleep(1) below must not take a whole 15.6 ms timer tick
    struct FineTimer {
        FineTimer() { timeBeginPeriod(1); }
        ~FineTimer() { timeEndPeriod(1); }
    } fine_timer;
    sim::Blend blend;
    blend.remember(race, picture.scroll_x, picture.scroll_y);  // for the pictures before the first step
    const Clock::time_point start = Clock::now();
    Clock::time_point last_tick = start;
    Clock::duration owed{};
    DWORD over_at = 0;
    long long pictures = 0;
    bool left = false;
    while (true) {
        if (!window_.pump()) {
            left = true;
            break;
        }
        bool paused = false;
        if (menu) {
            WindowInput input = window_.take_input();
            if (menu->is_open() && pad) {
                for (const int vk : pad->menu_keys(window_.hwnd())) input.keys.push_back({vk, 0, false, false});
            }
            menu->input(input);
            if (menu->has_jump()) {  // the teleporter leaves this race for another
                left = true;
                break;
            }
            paused = menu->is_open();
        }
        if (sound) sound->set_paused(paused);
        // the Escape that closed the F10 menu does not leave the race, also while it is held down
        if (!paused && window_.key_down(VK_ESCAPE) && !(menu && menu->swallows(VK_ESCAPE))) {
            left = true;
            break;
        }
        const Clock::time_point tick = Clock::now();
        if (!paused) owed = std::min<Clock::duration>(owed + (tick - last_tick), 10 * kStep);
        last_tick = tick;
        const DWORD now = GetTickCount();
        // every human car: the first with the keys of player 1 and the first pad, the second (against a friend) with
        // those of player 2 and the second pad
        std::size_t human = 0;
        for (sim::Vehicle& car : race.vehicles) {
            if (!car.is_human() || human >= keys.size()) continue;
            const KeyBindings& k = keys[human];
            const int pad_index = static_cast<int>(human++);
            if (car.control == 2) continue;  // the autopilot drives it
            const auto down = [this](int key) { return window_.key_down(key); };
            const PadButtons held = pad ? pad->read(window_.hwnd(), pad_index) : PadButtons{};
            // a held key counts fully, else the pad as far as it is pressed
            const auto merge = [](bool key, float pad_value, bool& on, float& value) {
                on = key || pad_value > 0.0f;
                value = key ? 1.0f : pad_value;
            };
            sim::DriverKeys driver;
            merge(KeyBindings::down(k.accelerate, down), held.accelerate_value, driver.accelerate,
                  driver.accelerate_value);
            merge(KeyBindings::down(k.brake, down), held.brake_value, driver.brake, driver.brake_value);
            merge(KeyBindings::down(k.turn_left, down), held.left_value, driver.left, driver.left_value);
            merge(KeyBindings::down(k.turn_right, down), held.right_value, driver.right, driver.right_value);
            driver.fire = KeyBindings::down(k.fire, down) || held.fire;
            car.on_input(driver);
        }
        while (!paused && owed >= kStep && !race.is_over()) {
            blend.remember(race, picture.scroll_x, picture.scroll_y);
            race.step();
            picture.follow();
            owed -= kStep;
            if (sound) sound->apply(race.sound.take());
        }
        if (race.is_over() && (!over_at || paused)) over_at = now;
        if (over_at && now - over_at > 2000) break;  // the finish stays on screen for a moment

        // a window that was resized or maximised in the race: a new view, else the old one would be stretched by a
        // fraction (blurred) and the camera would keep the car in the middle of the old size
        const int w = window_.client_width(), h = window_.client_height();
        view = view_of(w, h);
        if (w > 0 && h > 0 && (view.width != picture.view_width || view.height != picture.view_height)) {
            picture.view_width = frame.width = view.width;
            picture.view_height = frame.height = view.height;
            picture.settle();
            blend.remember(race, picture.scroll_x, picture.scroll_y);
        }

        const bool between = !original && !race.is_over();
        if (between) {
            const float t = std::chrono::duration<float>(owed) / std::chrono::duration<float>(kStep);
            blend.apply(race, t, picture.scroll_x, picture.scroll_y);
        }
        frame.pixels = picture.render().pixels;
        // before the restore: the names stay on their cars between the steps
        if (hud) {
            sim::draw_race_hud(frame.pixels, frame.width, frame.height, track.palette, fonts, race,
                               race.vehicles[race.player()],
                               setup.show_names ? picture.name_tags() : std::vector<sim::NameTag>{});
        }
        if (between) blend.restore(race, picture.scroll_x, picture.scroll_y);
        pictures++;
        bool drawn = false;
        if (w > 0 && h > 0) {
            if (paused) {
                Image still = enlarge_view(frame.pixels, view, track.palette, w, h);
                menu->draw(still);
                drawn = presenter_.draw(still);
            } else {
                drawn = presenter_.draw_view(frame, track.palette, w, h, frame.width / 2, frame.height / 2, view.scale);
            }
        }
        Sleep(drawn && !paused ? 1 : 15);
    }
    if (sound) {
        sound->set_paused(false);
        sound->end_race(false);
    }
    re::log_line("race %s: %lld pictures in %.1f s", setup.track.c_str(), pictures,
                 std::chrono::duration<double>(Clock::now() - start).count());
    window_.take_input();                     // the keys of the race are not for the menus
    if (pad) pad->menu_keys(window_.hwnd());  // nor is a button still held at the finish

    result = sim::result_of(race, !left);
    for (const RacerResult& r : result.order) {
        const sim::Vehicle& v = race.vehicles[static_cast<std::size_t>(r.entry)];
        re::log_line("race over: %s place %d time %u laps %d", v.view_name.c_str(), v.view_rank, r.time, r.laps_done);
    }
    seed = GetTickCount();
    return result;
}

}  // namespace funk
