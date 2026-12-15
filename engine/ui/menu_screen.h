#pragma once
// The menus in a window: owns what the flow needs, turns window input into steps of the original's 16 ms and draws the
// current page scaled to the window.
#include <cstdint>
#include <memory>
#include <string>

#include "flow/race_setup.h"
#include "gfx/image.h"
#include "platform/window.h"
#include "ui/menu_flow.h"

namespace funk::ui {

class MenuScreen {
public:
    // `save_dir` is where new players are written (empty: they are kept for this run only).
    // `runner` plays the races; the stub is used if it is null.
    MenuScreen(const std::string& game_dir, const std::string& save_dir, RaceRunner* runner = nullptr);

    // false with a reason if the game data cannot be read.
    bool ok(std::string& error) const;
    // Lets `elapsed_ms` pass: the input counts for the first step, the steps follow at 16 ms each (at most ten).
    void update(const WindowInput& input, std::uint32_t elapsed_ms);
    // The page, scaled by whole numbers where the window allows it and centred; black around it.
    Image frame(int width, int height);
    bool quit() const { return flow_ && flow_->quit(); }
    // The middle of page pixel (px, py) in the window, as the last frame put the page.
    void to_window(int px, int py, int& wx, int& wy) const {
        wx = origin_x_ + px * scale_ + scale_ / 2;
        wy = origin_y_ + py * scale_ + scale_ / 2;
    }
    MenuFlow& flow() { return *flow_; }

private:
    // The window pixel in page pixels; false outside the page.
    bool to_page(int wx, int wy, int& px, int& py) const;

    Resources resources_;
    std::unique_ptr<Session> session_;
    StubRaceRunner stub_;
    RaceRunner* runner_;
    std::unique_ptr<MenuFlow> flow_;
    std::string error_;
    std::uint32_t owed_ = 0;
    // where the last frame put the page
    int scale_ = 1, origin_x_ = 0, origin_y_ = 0, page_w_ = 0, page_h_ = 0;
};

}  // namespace funk::ui
