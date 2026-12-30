#pragma once
// A menu: a page of controls and what the program does with it (OpenMenu, src/shell/app.cpp). A menu sets its handlers
// up when it opens, reacts to commands of its controls and tells the flow where to go next through `request`.
#include <memory>
#include <string>

#include "platform/input.h"
#include "ui/page.h"

namespace funk::ui {

// Where the program goes from a menu. The numbers are the arguments of the original's functions
// (Unk0x010dac60::Unk0x00430350, GoOn and GoBack, src/menus/signin.cpp).
enum class Go {
    kNone,
    kStartGame,  // 0x430350: `a` the kind of race, `b` the number of humans
    kGoOn,       // GoOn (0x430550): `a` the stage
    kGoBack,     // GoBack (0x4304c0): `a` the stage
    kRace,       // ShowTrackSelection (0x430030): puts the field together and runs the race
    kOpen,       // opens the page `page` (OpenMenu), after the dialog `dialog` if there is one; a dialog without a
                 // page comes back to the one under it
    kClose,      // a dialog is done
    kSettings,   // the preferences menu (0x42aeb0)
    kPrefsDone,  // the option pages are left, `a` 1 saved, 0 cancelled: the main menu
    kKeysDone,   // the page before a race against a friend is left, `a` 1 on to the race, 0 to the main menu
    kQuit,       // ShowQuit (0x42bc80)
    kDemo,       // StartDemo (0x4303d0): the main menu was left alone
};

struct Request {
    Go go = Go::kNone;
    int a = 0;
    int b = 0;
    std::string page;
    std::string dialog;
};

class Menu {
public:
    // `page_name` is the page file, e.g. "MainMenu.tbi"; its palette has the same name with the ending .pal.
    Menu(Resources& resources, const std::string& page_name);
    virtual ~Menu() = default;

    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }
    Page& page() { return *page_; }
    int width() const { return page_->width(); }
    int height() const { return page_->height(); }
    const Palette& palette() const { return *palette_; }

    // One step: input, then the handlers that run every step.
    virtual void step(const MouseState& state) { page_->step(state); }
    // Something outside the page shows that somebody is there: the wait for the demo race starts again.
    virtual void restart_idle() {}
    // A key went down: `vk` the virtual key, `ch` the character it types (0 if none).
    virtual void key(int /*vk*/, int /*ch*/, bool /*shift*/, bool /*ctrl*/) {}
    // A key went up.
    virtual void key_up(int /*vk*/) {}
    // The menu takes every key itself (a field waiting for a key to bind): Return and Escape press nothing.
    virtual bool wants_all_keys() const { return false; }
    // The menu takes the buttons of the mouse itself (a field waiting for a button or an axis to bind).
    virtual bool wants_mouse() const { return false; }
    // A field waits for the joystick: a game pad must not send the menu keys meanwhile.
    virtual bool wants_joystick() const { return false; }
    // What the mouse did since the last call, while wants_mouse.
    virtual void mouse_input(const WindowInput& /*input*/) {}
    void draw(Canvas& canvas) { page_->draw(canvas); }
    // What the page shows besides its controls, put on the page picture once it is in colours: the turning car models
    // (VehicleDisplay) have their own palette, so they cannot be drawn into the 8-bit canvas. Called by flow_picture.
    virtual void overlay(Image& /*page*/) {}

    // Set by the handlers, taken by the flow.
    Request take_request() {
        const Request r = request_;
        request_ = {};
        return r;
    }

protected:
    // The menu handler of the original (OnMainMenu and the like): (id, input) -> input.
    virtual int on_command(int /*id*/, int input) { return input; }
    // Connects on_command to the page; called by the constructors of the screens once they have set up.
    void open();
    Request request_;

private:
    std::unique_ptr<Page> page_;
    const Palette* palette_ = nullptr;
    bool ok_ = false;
    std::string error_;
};

}  // namespace funk::ui
