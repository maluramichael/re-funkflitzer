#include "ui/intro.h"

#include "flow/session.h"

namespace funk::ui {

namespace {
constexpr int kStepMs = 16;    // MenuScreen steps the flow every 16 ms
constexpr int kFrameMs = 50;   // Wait(-50, 1) in DrawIntro and DrawAnimation
constexpr int kWaitMs = 3000;  // the countdown of 3 on the one-second timer (RedrawScreen sends -2)
}  // namespace

// SetupIntro (0x42fd10), SetupAnimation (0x4306f0)
IntroLogo::IntroLogo(Resources& resources, Session& session, const std::string& page, std::string next)
    : Menu(resources, page), session_(session), next_(std::move(next)) {
    if (!ok()) return;
    animation_ = lower(page) == "sierra.tbi" ? 0xbb9 : 0x961;
    open();
}

// DrawIntro (0x42fd60), DrawAnimation (0x430740) and the -2 case of OnIntro (0x42fdd0)
void IntroLogo::step(const MouseState& state) {
    Menu::step(state);
    if (closed_) return;
    if (state.buttons & 6) return close(true);  // OnIntroButton: a mouse button down counts as a click
    if (countdown_ms_ >= 0) {
        countdown_ms_ -= kStepMs;
        if (countdown_ms_ <= 0) close(false);
        return;
    }
    Control* c = page().find(animation_);
    if (c == nullptr || c->frame_count <= 1) {
        countdown_ms_ = kWaitMs;
        return;
    }
    frame_ms_ += kStepMs;
    if (frame_ms_ < kFrameMs) return;
    frame_ms_ -= kFrameMs;
    ++c->frame;
    ++c->redraw;
    if (c->frame >= c->first_frame + c->frame_count) {
        c->frame = c->first_frame + c->frame_count - 1;
        countdown_ms_ = kWaitMs;
    }
}

void IntroLogo::key(int, int, bool, bool) {
    if (!closed_) close(true);
}

void IntroLogo::close(bool skipped) {
    closed_ = true;
    // ShowIntro and IsDemo return the skip: PlayIntro goes on to the next logo and the film only when nothing was
    if (!skipped && lower(next_) == "intro.avi") session_.play_intro_film = true;
    const std::string page = skipped || lower(next_) == "intro.avi" ? "MainMenu.tbi" : next_;
    request_ = {Go::kOpen, 0, 0, page, ""};
}

}  // namespace funk::ui
