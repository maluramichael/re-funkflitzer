#pragma once
// The page before a race against a friend (race_setup.tbi, src/menus/racesetup.cpp): the names and the keys of both
// players, and who has which side of the screen.
#include "flow/session.h"
#include "ui/key_fields.h"
#include "ui/menu.h"

namespace funk::ui {

class RaceKeys : public Menu {
public:
    RaceKeys(Resources& resources, Session& session);  // SetupRaceSetup, 0x42f9e0
    void step(const MouseState& state) override;
    void key(int vk, int ch, bool shift, bool ctrl) override;
    void key_up(int vk) override;
    bool wants_all_keys() const override { return fields_.waits_for_key(); }
    bool wants_mouse() const override { return fields_.waits_for_mouse(); }
    bool wants_joystick() const override { return fields_.waits_for_joystick(); }
    void mouse_input(const WindowInput& input) override { fields_.mouse(input); }

private:
    int on_command(int id, int input) override;              // OnRaceSetup, 0x42fc60
    void draw_name(Control& box, int seat, Canvas& canvas);  // DrawPlayerName, 0x42fb90

    Session& session_;
    KeyFields fields_;
    const TbFont* font_ = nullptr;
};

}  // namespace funk::ui
