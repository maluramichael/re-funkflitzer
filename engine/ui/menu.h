#pragma once
// A menu: a page of controls and what the program does with it (OpenMenu, src/shell/app.cpp). A menu sets its handlers
// up when it opens, reacts to commands of its controls and tells the flow where to go next through `request`.
#include <memory>
#include <string>

#include "ui/page.h"

namespace funk::ui {

// Where the program goes from a menu. The numbers are the arguments of the original's functions.
enum class Go {
    kNone,
    kTrackSelection,  // ShowTrackSelection (0x430030): `a` kind of race, `b` its variant
    kSettings,        // the preferences menu (0x42aeb0)
    kQuit,            // ShowQuit (0x42bc80)
    kBack,            // the menu above this one
};

struct Request {
    Go go = Go::kNone;
    int a = 0;
    int b = 0;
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
    void step(const MouseState& state) { page_->step(state); }
    void draw(Canvas& canvas) { page_->draw(canvas); }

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
