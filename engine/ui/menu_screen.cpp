#include "ui/menu_screen.h"

#include <algorithm>

namespace funk::ui {

namespace {
constexpr std::uint32_t kStepMs = 16;  // the original's logic step
constexpr int kMaxSteps = 10;
}  // namespace

MenuScreen::MenuScreen(const std::string& game_dir, const std::string& save_dir, RaceRunner* runner)
    : runner_(runner != nullptr ? runner : &stub_) {
    if (!resources_.open(game_dir, error_)) return;
    session_ = std::make_unique<Session>(game_dir, save_dir);
    flow_ = std::make_unique<MenuFlow>(resources_, *session_, *runner_);
    flow_->start();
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
}

bool MenuScreen::to_page(int wx, int wy, int& px, int& py) const {
    if (page_w_ == 0 || wx < 0 || wy < 0) return false;
    px = (wx - origin_x_) / scale_;
    py = (wy - origin_y_) / scale_;
    return wx >= origin_x_ && wy >= origin_y_ && px < page_w_ && py < page_h_;
}

Image MenuScreen::frame(int width, int height) {
    Image out(width, height, 0xFF000000u);
    if (!flow_ || width <= 0 || height <= 0) return out;
    Menu& menu = flow_->current();
    Canvas canvas(menu.width(), menu.height());
    menu.draw(canvas);
    const Image page = canvas.to_image(menu.palette());
    page_w_ = page.width;
    page_h_ = page.height;
    scale_ = std::max(1, std::min(width / page.width, height / page.height));
    origin_x_ = (width - page.width * scale_) / 2;
    origin_y_ = (height - page.height * scale_) / 2;
    for (int y = 0; y < page.height * scale_; ++y) {
        const int oy = origin_y_ + y;
        if (oy < 0 || oy >= height) continue;
        for (int x = 0; x < page.width * scale_; ++x) {
            const int ox = origin_x_ + x;
            if (ox >= 0 && ox < width)
                out.pixels[static_cast<std::size_t>(oy) * width + ox] = page.at(x / scale_, y / scale_);
        }
    }
    return out;
}

}  // namespace funk::ui
