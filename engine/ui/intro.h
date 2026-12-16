#pragma once
// The logos before the main menu (src/menus/intro.cpp): sierra.tbi (ShowIntro, 0x42fd10) and tp_anm.tbi (IsDemo,
// 0x430820). Each runs its animation and then waits a little; a key or a click skips it and everything after it.
#include "ui/menu.h"

namespace funk {
struct Session;
}

namespace funk::ui {

class IntroLogo : public Menu {
public:
    // `page` sierra.tbi or tp_anm.tbi; `next` the page after it when nothing was skipped.
    IntroLogo(Resources& resources, Session& session, const std::string& page, std::string next);

    void step(const MouseState& state) override;
    void key(int vk, int ch, bool shift, bool ctrl) override;

private:
    void close(bool skipped);  // CloseIntro (0x42fe20), CloseAnimation (0x430810)

    Session& session_;
    std::string next_;
    int animation_ = 0;      // 0xbb9 or 0x961, the control that runs
    int frame_ms_ = 0;       // Wait(-50): a frame every 50 ms at most
    int countdown_ms_ = -1;  // g_introCountdown: three ticks of the one-second timer once the animation is done
    bool closed_ = false;
};

}  // namespace funk::ui
