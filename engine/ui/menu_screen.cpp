#include "ui/menu_screen.h"

#include <algorithm>

namespace funk::ui {

namespace {
constexpr std::uint32_t kStepMs = 16;  // the original's logic step
constexpr int kMaxSteps = 10;
}  // namespace

MenuScreen::MenuScreen(const std::string& game_dir, const std::string& save_dir, RaceRunner* runner, bool intro)
    : runner_(runner != nullptr ? runner : &stub_) {
    if (!resources_.open(game_dir, error_)) return;
    session_ = std::make_unique<Session>(game_dir, save_dir);
    flow_ = std::make_unique<MenuFlow>(resources_, *session_, *runner_);
    flow_->start(intro ? "sierra.tbi" : "MainMenu.tbi");
}

void MenuScreen::set_sound(audio::SoundSystem* sound) {
    sound_ = sound;
    resources_.sound.enabled = sound != nullptr;
    resources_.sound.commands.clear();
    // the flow started before anyone listened; during the logos there is no music
    if (sound_ && flow_ && lower(flow_->page()) == "mainmenu.tbi") sound_->play_menu_music();
}

void MenuScreen::flush_sound() {
    if (!resources_.sound.commands.empty() && sound_) sound_->apply(resources_.sound.take());
}

bool MenuScreen::ok(std::string& error) const {
    error = error_;
    return flow_ != nullptr;
}

void MenuScreen::update(const WindowInput& input, std::uint32_t elapsed_ms) {
    if (!flow_) return;
    for (const WindowInput::Key& k : input.keys) flow_->key(k.vk, k.ch, k.shift, k.ctrl);
    MouseState mouse;
    mouse.valid = to_page(input.mouse_x, input.mouse_y, mouse.x, mouse.y);
    if (!mouse.valid) mouse.x = mouse.y = 0;
    if (mouse.valid && input.pressed) mouse.buttons = input.double_click ? 6 : 2;
    owed_ = std::min(owed_ + elapsed_ms, kStepMs * kMaxSteps);
    // a press is one step long; a step is due at least once so that it is not lost
    int steps = static_cast<int>(owed_ / kStepMs);
    if (steps == 0 && mouse.buttons != 0) steps = 1;
    owed_ -= std::min<std::uint32_t>(owed_, steps * kStepMs);
    for (int i = 0; i < steps && !flow_->quit(); ++i) {
        flow_->step(mouse);
        mouse.buttons = 0;
    }
    flush_sound();
}

bool MenuScreen::to_page(int wx, int wy, int& px, int& py) const {
    if (page_w_ == 0 || wx < at_.x || wy < at_.y) return false;
    px = static_cast<int>(static_cast<float>(wx - at_.x) / at_.scale);
    py = static_cast<int>(static_cast<float>(wy - at_.y) / at_.scale);
    return px < page_w_ && py < page_h_;
}

Image MenuScreen::frame(int width, int height) {
    if (!flow_ || width <= 0 || height <= 0) return Image(std::max(width, 0), std::max(height, 0), 0xFF000000u);
    Menu& menu = flow_->current();
    Canvas canvas(menu.width(), menu.height());
    menu.draw(canvas);
    flush_sound();
    const Image page = canvas.to_image(menu.palette());
    page_w_ = page.width;
    page_h_ = page.height;
    at_ = place(width, height, page.width, page.height);
    return letterbox(page, width, height, at_, blur_borders);
}

}  // namespace funk::ui
