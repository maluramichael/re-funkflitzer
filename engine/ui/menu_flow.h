#pragma once
// The way through the menus: from the main menu over the player's name, the track and the car to a race, and from the
// race over the results back to the main menu. This is what the original's Unk0x010dac60 (GoOn, GoBack, the start of a
// race, src/menus/signin.cpp) and the Open... functions of the screens do.
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "flow/race_setup.h"
#include "flow/session.h"
#include "ui/screens.h"

namespace funk::ui {

// What the player has after a jump of the teleporter: the upgrades they carry, those of a new game (none), or all.
enum class Kit { Carried, Fresh, Full };

// A race the teleporter of the F10 menu asks for.
struct Jump {
    std::string track;  // TrackInfo::name
    std::string title;
    int car = 0;  // 1 to 4, 0 the player's own
    Kit kit = Kit::Carried;
};

class MenuFlow {
public:
    // `runner` plays the race when the field is set; the flow does not own anything it is given.
    MenuFlow(Resources& resources, Session& session, RaceRunner& runner);

    // Opens the main menu (or any page, for a look at it).
    void start(const std::string& page = "MainMenu.tbi");
    // The menu that gets the input and is on screen: a dialog if one is open.
    Menu& current() { return *menus_.back(); }
    Menu& page_menu() { return *menus_.front(); }  // the page under an open dialog
    bool dialog_open() const { return menus_.size() > 1; }
    const std::string& page() const { return page_; }
    // One step of input for the current menu; carries out what it asked for.
    void step(const MouseState& state);
    // A key for the current menu; Return and Escape then press its default or cancel control (HandleMenuKeys,
    // 0x409660).
    void key(int vk, int ch, bool shift, bool ctrl);
    void key_up(int vk);
    // The mouse for a field that waits for it; true: the menu took it, the press is no click.
    bool mouse(const WindowInput& input);
    bool quit() const { return quit_; }
    // From any page straight into a single race against the computer. It saves nothing.
    void jump(const Jump& to);
    // WM_CLOSE of the window (src/shell/window.cpp): ShowExitDialog over whatever page is open; "no" leaves the page as
    // it was.
    void ask_quit();
    Session& session() { return session_; }
    // Called when the option pages are left with "save" and when a race against a friend starts, with the settings as
    // they are now.
    std::function<void(const Prefs&)> on_prefs;
    // Races that were played, for the tests.
    int races() const { return races_; }

private:
    void open(const std::string& page);
    void handle(const Request& request);
    void leave_prefs(bool save);             // the option pages are done
    void save_settings();                    // SaveCurrentSettings: preferences and bindings, then on_prefs
    void start_game(int mode, int players);  // Unk0x00430350
    void go_on(int stage);                   // GoOn, 0x430550
    void go_back(int stage);                 // GoBack, 0x4304c0
    void play_result_sound();                // SetupRaceResults, the sounds
    void run_race();                         // ShowTrackSelection (0x430030) and ShowRaceResults (0x42f720)
    void apply_jump();                       // car and upgrades of the teleporter on the field
    void run_cup_race();                     // a race of a cup
    void run_demo();                         // StartDemo, 0x4303d0

    Resources& resources_;
    Session& session_;
    RaceRunner& runner_;
    std::vector<std::unique_ptr<Menu>> menus_;  // the page, a dialog above it
    std::string page_;
    std::string after_dialog_;
    Prefs prefs_before_;
    // the settings when the option pages were opened, what "cancel" goes back to; the bindings also of the page before
    // a race against a friend
    std::array<ControlBindings, 2> bindings_before_;
    bool quit_ = false;
    int races_ = 0;
    std::optional<Jump> jump_;   // of the race the teleporter started, until the player goes on to another
    int key_press_ = 0;          // the control Return or Escape presses: the pointer goes over it, then a click
    int key_press_steps_ = 0;    // steps of that left
    MouseState mouse_;           // the pointer of the last step
    MouseState pointer() const;  // where the pointer counts: the mouse, or the control the keys went to
    int focus_ = 0;              // g_focusControl
    bool pointer_set_ = false;   // ShowControl moved the pointer onto focus_
    int pointer_x_ = 0, pointer_y_ = 0;
    const Menu* pointer_menu_ = nullptr;  // the menu the pointer was put on
};

}  // namespace funk::ui
