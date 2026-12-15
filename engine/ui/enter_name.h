#pragma once
// The page that asks for the name of a player (enter_name.tbi, SetupEnterName 0x42b7e0 and OnEnterName 0x42bb90 in
// src/menus/entername.cpp) and the dialog that says a name is taken (name_taken.tbi, SetupNameTaken 0x42b730).
#include "flow/session.h"
#include "ui/menu.h"
#include "ui/widgets.h"

namespace funk::ui {

class EnterName : public Menu {
public:
    EnterName(Resources& resources, Session& session);
    void step(const MouseState& state) override;
    void key(int vk, int ch, bool shift, bool ctrl) override;
    const EditField& edit() const { return edit_; }

private:
    int on_command(int id, int input) override;
    int scroll_input(Control& button, int input);  // OnNameScrollButton, 0x42b9b0
    int button_input(Control& button, int input);  // OnEnterNameButton, 0x42b9f0
    void finish(int choice);

    Session& session_;
    EditField edit_;
    int new_difficulty_ = 0;
    int choice_ = 0;  // g_enterNameChoice: 0x70b back, 0x70c take the name
};

class NameTaken : public Menu {
public:
    explicit NameTaken(Resources& resources);

private:
    int on_command(int id, int input) override;
    int button_input(Control& button, int input);  // OnNameTakenButton, 0x42b770

    bool closed_ = false;
};

}  // namespace funk::ui
