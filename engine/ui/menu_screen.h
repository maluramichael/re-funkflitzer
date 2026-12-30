#pragma once
// The menus in a window: owns what the flow needs, turns window input into steps of the original's 16 ms and draws the
// current page scaled to the window.
#include <cstdint>
#include <memory>
#include <string>

#include "audio/sound_system.h"
#include "data/avi.h"
#include "flow/race_setup.h"
#include "gfx/image.h"
#include "gfx/letterbox.h"
#include "platform/input.h"
#include "ui/internal_menu.h"
#include "ui/menu_flow.h"

namespace funk::ui {

// The page of the flow with an open dialog in its middle (RunDialog); `dialog_x`, `dialog_y` get where the dialog
// sits.
Image flow_picture(MenuFlow& flow, int* dialog_x = nullptr, int* dialog_y = nullptr);

class MenuScreen {
public:
    // `save_dir` is where new players are written (empty: they are kept for this run only).
    // `runner` plays the races; the stub is used if it is null. `intro`: the logos and the film come first (PlayIntro,
    // 0x404f30), else the main menu.
    MenuScreen(const std::string& game_dir, const std::string& save_dir, RaceRunner* runner = nullptr,
               bool intro = false);

    // false with a reason if the game data cannot be read.
    bool ok(std::string& error) const;
    // Lets `elapsed_ms` pass: the input counts for the first step, the steps follow at 16 ms each (at most ten).
    void update(const WindowInput& input, std::uint32_t elapsed_ms);
    // The page centred in the window, scaled after section 5 of the playbook (gfx/letterbox), blurred or black around
    // it.
    Image frame(int width, int height);
    bool blur_borders = true;  // borders = blur|black
    bool quit() const { return flow_ && flow_->quit(); }
    // The middle of page pixel (px, py) in the window, as the last frame put the page.
    void to_window(int px, int py, int& wx, int& wy) const {
        wx = at_.x + static_cast<int>((static_cast<float>(px) + 0.5f) * at_.scale);
        wy = at_.y + static_cast<int>((static_cast<float>(py) + 0.5f) * at_.scale);
    }
    MenuFlow& flow() { return *flow_; }
    // The F10 menu over these menus; the race runner of the app gets it from internal(). `allowed` false (a hidden or
    // unattended run): it never opens. Call after ok().
    void enable_internal_menu(InternalHost host, bool allowed);
    InternalMenu* internal() { return internal_.get(); }
    // Intro.avi after the logos (PlayIntroVideo, 0x405080): runs at its own speed, a key or a click ends it.
    bool film_playing() const { return film_ != nullptr; }
    // Plays the sounds and the music of the menus on `sound` (nullptr = silent, the default); starts the menu music.
    void set_sound(audio::SoundSystem* sound);

private:
    void step(MouseState mouse, bool pressed, const WindowInput& input, std::uint32_t elapsed_ms);
    void flush_sound();
    void start_film();
    void film_step(const WindowInput& input, std::uint32_t elapsed_ms);
    void end_film();
    // The window pixel in page pixels; false outside the page.
    bool to_page(int wx, int wy, int& px, int& py) const;

    Resources resources_;
    std::unique_ptr<Session> session_;
    StubRaceRunner stub_;
    RaceRunner* runner_;
    std::unique_ptr<MenuFlow> flow_;
    std::unique_ptr<InternalMenu> internal_;
    audio::SoundSystem* sound_ = nullptr;
    std::string error_;
    std::uint32_t owed_ = 0;
    bool focused_ = true;              // of the last input
    int window_w_ = 0, window_h_ = 0;  // of the last frame
    bool repeating_ = false;           // a press of this page is still held down
    // where the last frame put the page
    Placement at_;
    int page_w_ = 0, page_h_ = 0;
    int dialog_x_ = 0, dialog_y_ = 0;  // where an open dialog sits on the page
    std::string game_dir_;
    std::unique_ptr<AviFilm> film_;
    Image film_frame_;
    double film_ms_ = 0;  // since the film started
    int film_shown_ = 0;  // pictures decoded so far
};

}  // namespace funk::ui
