#include "ui/enter_name.h"

namespace funk::ui {

namespace {
constexpr int kBack = 0x70b;
constexpr int kTake = 0x70c;
constexpr int kPlayerNumber = 0x70a;
constexpr int kEdit = 0x711;
constexpr std::initializer_list<int> kScrollButtons = {0x709, 0x70e};
constexpr std::initializer_list<int> kNameButtons = {0x70d, 0x712};
const std::vector<int> kDifficultyChoices = {0x70f, 0x710};
}  // namespace

// 0x0042b7e0
EnterName::EnterName(Resources& resources, Session& session) : Menu(resources, "enter_name.tbi"), session_(session) {
    if (!ok()) return;
    PlayerFile& profile = session_.profile(session_.player);
    profile = session_.players.load(session_.player);
    new_difficulty_ = profile.difficulty;

    edit_.text = profile.name;
    edit_.max_length = 11;
    edit_.text_color = 0xd;
    edit_.back_color = -1;
    edit_.sel_text_color = 0xde;
    edit_.sel_back_color = 0xd;
    edit_.cursor_color = 0xea;
    edit_.margin_x = 0x19;
    edit_.margin_y = 0x19;
    edit_.flags = 1;
    edit_.font = resources.font("edit.tbf");

    if (Control* edit = page().find(kEdit)) {
        edit->on_draw = [this](Control& c, Canvas& canvas) {
            c.draw(canvas);
            edit_.draw(c, canvas);
        };
        edit->on_change = [this](Control& c, int in) {
            const MouseState& mouse = page().mouse;
            if (mouse.buttons & 2) {
                if (in & 1)
                    edit_.click(c, mouse.x, true);
                else
                    edit_.active = false;
            }
            return in;
        };
    }
    page().set_frame(kPlayerNumber, session_.player - 1);
    if (Control* number = page().find(kPlayerNumber)) number->flags |= kFlagNoClick;
    for (int id : kScrollButtons) {
        if (Control* c = page().find(id)) c->on_change = [this](Control& b, int in) { return scroll_input(b, in); };
    }
    for (int id : kNameButtons) {
        if (Control* c = page().find(id)) c->on_change = [this](Control& b, int in) { return button_input(b, in); };
    }
    for (int id : kDifficultyChoices) {
        if (Control* c = page().find(id)) {
            c->on_change = [this](Control& b, int in) {
                return choice_input(b, in, kDifficultyChoices, new_difficulty_, page().mouse.buttons);
            };
            c->on_change(*c, 0);  // draws the chosen one as chosen before the first step
        }
    }
    open();
}

void EnterName::step(const MouseState& state) {
    Menu::step(state);
    edit_.tick();
}

void EnterName::key(int vk, int ch, bool shift, bool ctrl) {
    if (Control* edit = page().find(kEdit)) {
        edit_.key(*edit, vk, ch, shift, ctrl);
        edit->redraw = 1;
    }
}

// 0x0042b9b0: the field slides in, a frame a step
int EnterName::scroll_input(Control& button, int input) {
    if (button.frame < button.first_frame + button.frame_count - 1) {
        ++button.frame;
        ++button.redraw;
        if (Control* edit = page().find(kEdit)) edit->redraw = 1;
    }
    return input;
}

// 0x0042b9f0: plays its pictures, then does what was chosen
int EnterName::button_input(Control& button, int input) {
    if (choice_ == 0) return input;
    if (button.frame < button.first_frame + button.frame_count - 1) {
        ++button.frame;
        ++button.redraw;
        return input;
    }
    if (button.id == kNameButtons.begin()[0]) finish(choice_);
    return input;
}

void EnterName::finish(int choice) {
    choice_ = 0;
    if (choice == kTake) {
        PlayerFile& profile = session_.profile(session_.player);
        profile = session_.players.read(edit_.text);
        profile.difficulty = new_difficulty_;
        if (session_.players.register_player(session_.player, profile)) {
            session_.players.save(profile);
            if (session_.player + 1 <= session_.human_count) {
                ++session_.player;
                request_ = {Go::kOpen, 0, 0, "enter_name.tbi", ""};
            } else {
                request_ = {Go::kGoOn, 0, 0, "", ""};
            }
        } else {
            request_ = {Go::kOpen, 0, 0, "enter_name.tbi", "name_taken.tbi"};
        }
    } else if (choice == kBack) {
        if (session_.player > 1) {
            --session_.player;
            request_ = {Go::kOpen, 0, 0, "enter_name.tbi", ""};
        } else {
            request_ = {Go::kGoBack, 0, 0, "", ""};
        }
    }
}

// 0x0042bb90
int EnterName::on_command(int id, int input) {
    if (id >= kBack && id <= kTake) choice_ = id;
    return input;
}

// 0x0042b730
NameTaken::NameTaken(Resources& resources) : Menu(resources, "name_taken.tbi") {
    if (!ok()) return;
    if (Control* c = page().find(0xb56)) {
        c->on_change = [this](Control& b, int in) { return button_input(b, in); };
        c->flags |= kFlagNew | kFlagFollow;  // SetControlFlags(0x201, 0xb56)
    }
    open();
}

// 0x0042b770
int NameTaken::button_input(Control& button, int input) {
    if (closed_) {
        request_ = {Go::kClose, 0, 0, "", ""};
        return input;
    }
    if (button.frame < button.first_frame + button.frame_count - 1) {
        ++button.frame;
        ++button.redraw;
        if (Control* other = page().find(0xb54)) other->redraw = 1;
    }
    return input;
}

// 0x0042b7c0
int NameTaken::on_command(int id, int input) {
    if (id == 0xb55) closed_ = true;
    return input;
}

}  // namespace funk::ui
