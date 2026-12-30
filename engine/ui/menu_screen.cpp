#include "ui/menu_screen.h"

#include <algorithm>

#include "re/log.h"

namespace funk::ui {

namespace {
constexpr std::uint32_t kStepMs = 16;  // the original's logic step
constexpr int kMaxSteps = 10;
}  // namespace

Image flow_picture(MenuFlow& flow, int* dialog_x, int* dialog_y) {
    Menu& menu = flow.page_menu();
    Canvas canvas(menu.width(), menu.height());
    menu.draw(canvas);
    Image page = canvas.to_image(menu.palette());
    menu.overlay(page);
    if (!flow.dialog_open()) return page;
    // RunDialog (-7777, -7777): the dialog in the middle of the page, each in its own palette
    Menu& d = flow.current();
    Canvas over(d.width(), d.height());
    d.draw(over);
    Image dialog = over.to_image(d.palette());
    d.overlay(dialog);
    const int dx = (page.width - dialog.width) / 2;
    const int dy = (page.height - dialog.height) / 2;
    for (int y = 0; y < dialog.height; ++y) {
        const int ty = dy + y;
        if (ty < 0 || ty >= page.height) continue;
        for (int x = 0; x < dialog.width; ++x) {
            const int tx = dx + x;
            if (tx < 0 || tx >= page.width) continue;
            page.pixels[static_cast<std::size_t>(ty) * page.width + tx] =
                dialog.pixels[static_cast<std::size_t>(y) * dialog.width + x];
        }
    }
    if (dialog_x) *dialog_x = dx;
    if (dialog_y) *dialog_y = dy;
    return page;
}

MenuScreen::MenuScreen(const std::string& game_dir, const std::string& save_dir, RaceRunner* runner, bool intro)
    : runner_(runner != nullptr ? runner : &stub_), game_dir_(game_dir) {
    if (!resources_.open(game_dir, error_)) return;
    session_ = std::make_unique<Session>(game_dir, save_dir);
    flow_ = std::make_unique<MenuFlow>(resources_, *session_, *runner_);
    flow_->start(intro ? "sierra.tbi" : "MainMenu.tbi");
}

void MenuScreen::enable_internal_menu(InternalHost host, bool allowed) {
    if (flow_) internal_ = std::make_unique<InternalMenu>(game_dir_, *session_, std::move(host), allowed);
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
    if (film_) return film_step(input, elapsed_ms);
    WindowInput rest = input;
    // over the F10 menu the menus stand still
    if (internal_ && internal_->input(rest) && !internal_->has_jump()) return;
    for (const WindowInput::Key& k : rest.keys) flow_->key(k.vk, k.ch, k.shift, k.ctrl);
    for (const int vk : rest.released) flow_->key_up(vk);
    const bool taken = flow_->mouse(rest);
    // switching programs and moving the mouse beside the page count as somebody being there (WM_ACTIVATEAPP,
    // MainWindow::Update 0x40a780)
    if (rest.focused != focused_ || rest.minimized || rest.mouse_dx != 0 || rest.mouse_dy != 0)
        flow_->current().restart_idle();
    focused_ = rest.focused;
    MouseState mouse;
    mouse.valid = to_page(rest.mouse_x, rest.mouse_y, mouse.x, mouse.y);
    if (mouse.valid && flow_->dialog_open()) {  // a dialog takes the pointer in its own pixels, nothing outside it
        Menu& d = flow_->current();
        mouse.x -= dialog_x_;
        mouse.y -= dialog_y_;
        mouse.valid = mouse.x >= 0 && mouse.y >= 0 && mouse.x < d.width() && mouse.y < d.height();
    }
    if (!mouse.valid) mouse.x = mouse.y = 0;
    step(mouse, mouse.valid && rest.pressed && !taken, rest, elapsed_ms);
    // a jump of the teleporter, from here or out of the race of a step: run it, and the next one asked for in it
    while (internal_ && internal_->has_jump()) {
        repeating_ = false;
        flow_->jump(internal_->take_jump());
    }
    if (session_->play_intro_film) start_film();
    flush_sound();
}

// The steps the time owes: the first one gets the press, those after it the held button.
void MenuScreen::step(MouseState mouse, bool pressed, const WindowInput& input, std::uint32_t elapsed_ms) {
    repeating_ = input.held && (repeating_ || pressed);
    mouse.buttons = pressed ? (input.double_click ? 6 : 2) : repeating_ ? 8 : 0;
    owed_ = std::min(owed_ + elapsed_ms, kStepMs * kMaxSteps);
    // a press is one step long; a step is due at least once so that it is not lost
    int steps = static_cast<int>(owed_ / kStepMs);
    if (steps == 0 && pressed) steps = 1;
    owed_ -= std::min<std::uint32_t>(owed_, steps * kStepMs);
    for (int i = 0; i < steps && !flow_->quit() && !(internal_ && internal_->has_jump()); ++i) {
        const Menu* menu = &flow_->current();
        const std::string page = flow_->page();
        flow_->step(mouse);
        // ResetMouse (0x00438fd0) after a new page or dialog: the button that is still held does not reach it
        if (!flow_->quit() && (&flow_->current() != menu || flow_->page() != page)) repeating_ = false;
        mouse.buttons = repeating_ ? 8 : 0;
    }
}

// PlayIntro (0x404f30): the music stops, the film plays with its own sound, then the menu music comes
void MenuScreen::start_film() {
    session_->play_intro_film = false;
    repeating_ = false;  // ResetMouse in RestoreAfterVideo (0x00405010)
    film_ = std::make_unique<AviFilm>();
    std::string error;
    if (!film_->load(game_dir_ + "/Intro.avi", error)) {  // PlayVideoFile: no file, no film
        re::log_line("no intro film: %s", error.c_str());
        film_.reset();
        return;
    }
    film_ms_ = 0;
    film_shown_ = 0;
    film_frame_ = Image(film_->width(), film_->height(), 0xFF000000u);
    resources_.sound.commands.clear();  // the music of the main menu waits for the film
    if (sound_) {
        sound_->stop_all();
        auto pcm = std::make_shared<audio::Pcm>();
        pcm->channels = film_->audio_channels();
        pcm->rate = film_->audio_rate();
        pcm->samples = film_->audio();
        if (pcm->channels > 0 && pcm->rate > 0 && !pcm->samples.empty()) sound_->play_film(pcm);
    }
}

// HandleVideoMessage (0x404ec0): a typed key or a click ends the film, so does its end
void MenuScreen::film_step(const WindowInput& input, std::uint32_t elapsed_ms) {
    if (input.pressed || !input.keys.empty()) return end_film();
    film_ms_ += elapsed_ms;
    const int due = static_cast<int>(film_ms_ * film_->fps() / 1000.0) + 1;
    while (film_shown_ < due) {
        if (!film_->next_frame(film_frame_)) return end_film();
        ++film_shown_;
    }
}

void MenuScreen::end_film() {
    film_.reset();
    if (sound_) {
        sound_->stop_film();
        sound_->play_menu_music();
    }
}

bool MenuScreen::to_page(int wx, int wy, int& px, int& py) const {
    return page_w_ != 0 && to_picture(at_, wx, wy, page_w_, page_h_, px, py);
}

Image MenuScreen::frame(int width, int height) {
    if (!flow_ || width <= 0 || height <= 0) return Image(std::max(width, 0), std::max(height, 0), 0xFF000000u);
    if (film_) {  // the film in its own size in the middle of the 800x600 screen (flag 4), black around it
        Image screen(800, 600, 0xFF000000u);
        const int fx = (screen.width - film_frame_.width) / 2, fy = (screen.height - film_frame_.height) / 2;
        for (int y = 0; y < film_frame_.height; ++y) {
            if (fy + y < 0 || fy + y >= screen.height) continue;
            for (int x = 0; x < film_frame_.width; ++x) {
                if (fx + x < 0 || fx + x >= screen.width) continue;
                screen.pixels[static_cast<std::size_t>(fy + y) * screen.width + fx + x] =
                    film_frame_.pixels[static_cast<std::size_t>(y) * film_frame_.width + x];
            }
        }
        return letterbox(screen, width, height, place(width, height, screen.width, screen.height), false);
    }
    if (width != window_w_ || height != window_h_) flow_->current().restart_idle();  // the window was resized
    window_w_ = width;
    window_h_ = height;
    Image page = flow_picture(*flow_, &dialog_x_, &dialog_y_);
    flush_sound();
    page_w_ = page.width;
    page_h_ = page.height;
    at_ = place(width, height, page.width, page.height);
    Image out = letterbox(page, width, height, at_, blur_borders);
    if (internal_) internal_->draw(out);
    return out;
}

}  // namespace funk::ui
