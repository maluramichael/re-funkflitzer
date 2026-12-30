#include "sdl_race.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <thread>
#include <vector>

#include "gfx/letterbox.h"
#include "re/log.h"
#include "sim/race_hud.h"
#include "sim/race_runner.h"

namespace funk {

Image race_frame(sim::RacePicture& picture, const Track& track, const HudFonts* fonts, const sim::RaceSim& sim,
                 bool names) {
    const Surface& surface = picture.render();
    Image image(surface.width, surface.height);
    for (std::size_t i = 0; i < image.pixels.size(); ++i) {
        image.pixels[i] = track.palette[surface.pixels[i]] | 0xFF000000u;
    }
    if (fonts != nullptr) sim::draw_race_texts(image, *fonts, sim, picture, names);
    return image;
}

PadButtons SdlRaceWindow::pad(int seat) {
    return pad_ != nullptr ? pad_->read(window_, static_cast<std::size_t>(seat)) : PadButtons{};
}

std::vector<int> SdlRaceWindow::pad_menu_keys() {
    return pad_ != nullptr ? pad_->menu_keys(window_) : std::vector<int>{};
}

bool SdlRaceWindow::show(const IndexedImage& frame, const Palette& palette, const RaceView& view,
                         ui::InternalMenu* open_menu) {
    Image image(frame.width, frame.height);
    std::transform(frame.pixels.begin(), frame.pixels.end(), image.pixels.begin(),
                   [&palette](std::uint8_t index) { return palette[index] | 0xFF000000u; });
    if (open_menu != nullptr) {
        // the F10 menu is drawn in window pixels, a zoomed view is too small for it
        const int w = static_cast<int>(static_cast<float>(image.width) * view.scale);
        const int h = static_cast<int>(static_cast<float>(image.height) * view.scale);
        const Placement at{view.scale, (width() - w) / 2, (height() - h) / 2, w, h};
        image = letterbox(image, width(), height(), at, false);
        open_menu->draw(image);
    }
    if (performance_ != nullptr) performance_->display.frame();
    window_.present(image.pixels.data(), image.width, image.height);
    return true;
}

void SdlRaceWindow::wait(bool /*drawn*/, bool /*paused*/) {
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
}

RaceResult SdlRaceRunner::run(const RaceSetup& setup) {
    const struct Racing {
        bool& flag;
        explicit Racing(bool& f) : flag(f) { flag = true; }
        ~Racing() { flag = false; }
    } racing(racing_);
    sim::RaceSim race;
    Track track;
    HudFonts fonts;
    std::string error;
    if (!load_track(game_dir_ + "/Data", setup.track, track, error) ||
        !race.load(sim::options_for(setup, game_dir_, seed, autopilot_), error)) {
        re::log_line("race %s: %s", setup.track.c_str(), error.c_str());
        return {};
    }
    const bool hud = fonts.load(game_dir_ + "/Data", error);  // without the fonts the race has only the picture
    if (!hud) re::log_line("race %s: no text: %s", setup.track.c_str(), error.c_str());
    // GammaOffset of game.ini: tenths of the slider per track
    apply_gamma(track.palette, setup.gamma + race.game_ini.get_int("GammaOffset", race.track_name, 0) * 10);
    sim::RacePicture picture(race, track, game_dir_ + "/Data");
    picture.show_map = setup.show_map;
    picture.flip_view = setup.flip_view;
    picture.show_ambient(setup.ambient);
    picture.settle();
    sound_.begin_race(setup.track, race.game_ini.get_int(race.track_name, "MusicID", 0));
    re::log_line("race %s: %zu cars, %d laps", setup.track.c_str(), race.vehicles.size(), race.race.laps);
    window_.set_content_size(picture.view_width, picture.view_height);

    SdlRaceWindow race_window(window_, &input_, pad, performance);
    RaceLoopOptions options;
    options.devices = &devices;
    options.pause_keys = load_pause_keys(game_dir_);
    options.menu = menu;
    options.performance = performance;
    options.sound = &sound_;
    sim::RaceIntro intro;
    if (load_intro(setup, race, game_dir_, intro)) options.intro = &intro;
    options.zoom = original ? nullptr : &zoom;
    options.fonts = hud ? &fonts : nullptr;
    options.names = setup.show_names;
    const bool finished = run_race_loop(race_window, race, picture, track, options);
    sound_.end_race(false);
    input_.take(window_);                         // the keys of the race are not for the menus
    if (pad != nullptr) pad->menu_keys(window_);  // nor is a button still held at the finish
    seed = seed * 0x343fdu + 0x269ec3u;

    const RaceResult result = sim::result_of(race, finished);
    for (const RacerResult& r : result.order) {
        const sim::Vehicle& v = race.vehicles[static_cast<std::size_t>(r.entry)];
        re::log_line("race over: %s place %d time %u laps %d", v.view_name.c_str(), v.view_rank, r.time, r.laps_done);
    }
    return result;
}

}  // namespace funk
