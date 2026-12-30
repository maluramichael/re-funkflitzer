#pragma once
// The main menu (SetupMainMenu 0x405210, OnMainMenu 0x405470, the handlers at 0x405350 and 0x4053b0).
#include "ui/menu.h"

namespace funk::ui {

class MainMenu : public Menu {
public:
    explicit MainMenu(Resources& resources);
    void step(const MouseState& state) override;
    void restart_idle() override { idle_steps_ = 0; }

    // Ids of its controls: the five choices, quit, and the gate that opens when one is chosen.
    enum : int {
        kVsComputer = 0x837,
        kTimeTrial = 0x838,
        kVsFriend = 0x839,
        kSettings = 0x83a,
        kWebsite = 0x83b,
        kQuit = 0x83c,
        kGate = 0x83e,
    };

protected:
    int on_command(int id, int input) override;

private:
    int choice_input(Control& control, int input);  // 0x405350
    int gate_input(Control& control, int input);    // 0x4053b0
    int chosen_ = 0;                                // global 0x0046ff54, the choice the gate opens for
    int idle_steps_ = 0;                            // g_menuTimeout, in steps instead of timer seconds
    int last_x_ = 0, last_y_ = 0;                   // the pointer of the last step
};

// exit_rc.tbi, "really leave?" (src/menus/exitmenu.cpp): the picture runs in while it is open; yes runs it back out
// and ends the game, no closes it.
class ExitDialog : public Menu {
public:
    explicit ExitDialog(Resources& resources);

protected:
    int on_command(int id, int input) override;  // OnExitDialog, 0x42bc50

private:
    int animate(Control& bar, int input);  // AnimateExitDialog, 0x42bbf0
    int choice_ = 0;                       // g_exitChoice: 1 yes, 2 no
};

}  // namespace funk::ui
