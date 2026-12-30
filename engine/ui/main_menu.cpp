#include "ui/main_menu.h"

namespace funk::ui {

namespace {
constexpr int kFirstChoice = 0x837;
constexpr int kLastChoice = 0x83d;       // the controls that start hidden: 0x83d has no picture in the page
constexpr int kDemoSteps = 90'000 / 16;  // 90 s of the original's 16 ms steps
}  // namespace

// 0x00405210
MainMenu::MainMenu(Resources& resources) : Menu(resources, "MainMenu.tbi") {
    if (!ok()) return;
    if (Control* gate = page().find(kGate)) {
        gate->on_change = [this](Control& c, int in) { return gate_input(c, in); };
        gate->on_release = [this](int id, int in) { return on_command(id, in); };
    }
    for (int id = kFirstChoice; id <= kLastChoice; ++id) {
        Control* c = page().find(id);
        if (c == nullptr) continue;
        c->on_change = [this](Control& control, int in) { return choice_input(control, in); };
        c->on_release = [this](int i, int in) { return on_command(i, in); };
        c->flags |= kFlagHidden;  // they show when the mouse is over them
    }
    open();
}

// The timer part of OnMainMenu: 90 s in which the mouse neither moves nor is held, keys do not count.
void MainMenu::step(const MouseState& state) {
    Menu::step(state);
    if (state.x != last_x_ || state.y != last_y_ || state.buttons != 0) restart_idle();
    last_x_ = state.x;
    last_y_ = state.y;
    if (chosen_ == 0 && request_.go == Go::kNone && ++idle_steps_ >= kDemoSteps) {
        restart_idle();
        request_ = {Go::kDemo, 0, 0, {}, {}};
    }
}

// 0x00405350: a choice shows while the mouse is over it, pressing it is the choice
int MainMenu::choice_input(Control& control, int input) {
    if (!(input & 1)) {
        control.flags |= kFlagHidden;
    } else {
        if (control.flags & kFlagHidden) {
            control.flags &= ~static_cast<std::uint32_t>(kFlagHidden);
            control.frame = control.first_frame;
        } else {
            control.frame = control.first_frame + 1;
        }
        if (page().mouse.buttons & 6) return input | 0x300;
    }
    return input;
}

// 0x004053b0: once a choice is made the gate opens, then the choice is carried out
int MainMenu::gate_input(Control& control, int input) {
    if (chosen_ == 0) return input;
    if (control.frame < control.first_frame + control.frame_count - 1) {
        ++control.frame;
        control.redraw = 1;
        return input;
    }
    switch (chosen_) {
        case kVsComputer:
            request_ = {Go::kStartGame, 0, 1, {}, {}};
            break;
        case kTimeTrial:
            request_ = {Go::kStartGame, 1, 1, {}, {}};
            break;
        case kVsFriend:
            request_ = {Go::kStartGame, 2, 2, {}, {}};
            break;
        case kSettings:
            request_ = {Go::kSettings, 0, 0, {}, {}};
            break;
        case kWebsite:
            break;  // the original opens the game's web page; the engine opens no windows
        default:
            break;
    }
    chosen_ = 0;
    control.frame = control.first_frame;
    return input;
}

// 0x00405470
int MainMenu::on_command(int id, int input) {
    if (id == kQuit || id == -1) {  // ShowExitDialog
        request_ = {Go::kOpen, 0, 0, "MainMenu.tbi", "exit_rc.tbi"};
        return input;
    }
    if (id >= kFirstChoice && id < kQuit) {
        chosen_ = id;
        return input;
    }
    if (id >= kGate && id <= 0x840) return input & ~0x100;
    return input;
}

// SetupExitDialog, 0x42bbb0
ExitDialog::ExitDialog(Resources& resources) : Menu(resources, "exit_rc.tbi") {
    if (!ok()) return;
    if (Control* bar = page().find(0x200b)) {
        bar->flags |= kFlagTick | kFlagFollow;
        bar->on_change = [this](Control& c, int in) { return animate(c, in); };
    }
    open();
}

int ExitDialog::animate(Control& bar, int input) {
    const auto redraw_back = [this] {
        if (Control* c = page().find(0x2008)) c->redraw = 1;
    };
    if (choice_ == 1) {
        if (bar.frame > bar.first_frame) {
            --bar.frame;
            ++bar.redraw;
            redraw_back();
        } else {
            request_ = {Go::kQuit, 0, 0, "", ""};  // ExitWithoutStart
        }
    } else if (choice_ == 2) {
        request_ = {Go::kClose, 0, 0, "", ""};
    } else if (bar.frame < bar.first_frame + bar.frame_count - 1) {
        ++bar.frame;
        ++bar.redraw;
        redraw_back();
    }
    return input;
}

int ExitDialog::on_command(int id, int input) {
    if (id == 0x2009) choice_ = 1;
    if (id == 0x200a) choice_ = 2;
    return input;
}

}  // namespace funk::ui
