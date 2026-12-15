#include "ui/main_menu.h"

namespace funk::ui {

namespace {
constexpr int kFirstChoice = 0x837;
constexpr int kLastChoice = 0x83d;  // the controls that start hidden: 0x83d has no picture in the page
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
            request_ = {Go::kStartGame, 0, 1};
            break;
        case kTimeTrial:
            request_ = {Go::kStartGame, 1, 1};
            break;
        case kVsFriend:
            request_ = {Go::kStartGame, 2, 2};
            break;
        case kSettings:
            request_ = {Go::kSettings, 0, 0};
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
    if (id == kQuit || id == -1) {
        request_ = {Go::kQuit, 0, 0};
        return input;
    }
    if (id >= kFirstChoice && id < kQuit) {
        chosen_ = id;
        return input;
    }
    if (id >= kGate && id <= 0x840) return input & ~0x100;
    return input;
}

}  // namespace funk::ui
