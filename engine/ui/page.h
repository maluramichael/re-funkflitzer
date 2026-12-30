#pragma once
// A page of controls (TBInterface, src/shell/interface.cpp) and the controls of the library (TBIButton and its push
// and toggle classes, src/chaos/gui/tbibutton.cpp and button.cpp). A page draws its controls in the order of their
// ids, the pictures come from the animation the page names.
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "ui/canvas.h"
#include "ui/resources.h"

namespace funk::ui {

// Bits of TBHotspot::m_flags the menus use.
enum ControlFlags : std::uint32_t {
    kFlagTick = 0x1,        // gets input every step, even without the mouse over it (animating buttons)
    kFlagNew = 0x2,         // just added
    kFlagHidden = 0x4,      // not drawn
    kFlagPassive = 0x8,     // takes no input and is drawn behind what is there already
    kFlagDefault = 0x10,    // the control Return presses
    kFlagCancel = 0x20,     // the control Escape presses
    kFlagErase = 0x40,      // erases its last frame before it is drawn again
    kFlagFocusable = 0x80,  // the keys can reach it
    kFlagFromPage = 0x100,
    kFlagFollow = 0x200,  // gets input after the control that was clicked
    kFlagNoClick = 0x400,
};

// What the mouse is doing in a step (the globals of chaos/input/mouse.cpp and gui/button.h).
struct MouseState {
    int x = 0;
    int y = 0;
    // g_unk0x010dbf50: bit 1 (2) pressed in this step, bit 2 (4) double click, bit 3 (8) auto repeat in every step
    // after that while the button is held. UpdateInput (0x00438ee0) also keeps bit 0 (1) set from the press to the
    // release, so the original sees 3 or 5, then 9; the engine leaves bit 0 out until a control needs it.
    int buttons = 0;
    bool valid = true;  // g_unk0x010dbf4c: the pointer position counts
};

class Page;

// A control: a rectangle on the page with a run of frames of the page's animation (TBIButton, 0x70 bytes).
class Control {
public:
    Control(Page& page, const ButtonData& data);
    virtual ~Control() = default;

    ButtonData data;  // type, id and the fields as the page file had them
    int type;
    int id;
    int x, y, width, height;
    std::uint32_t flags;
    int state;
    unsigned first_frame = 0;
    unsigned frame_count = 0;
    unsigned frame = 0;
    int last_frame = -1;  // m_unk0x5c, the frame on the screen
    int origin_x = 0;
    int origin_y = 0;
    int redraw = 1;

    // draws the control instead of the frames, TBHotspot::m_draw
    std::function<void(Control&, Canvas&)> on_draw;
    // sees the input before the control does, TBHotspot::m_onClick; returns the input with the result bits
    std::function<int(Control&, int)> on_change;
    // the control was released: TBHotspot::m_onRelease, (id, input) -> input
    std::function<int(int, int)> on_release;

    bool contains(int px, int py) const { return px >= x && px < x + width && py >= y && py < y + height; }
    // TBIButton::Draw, 0x43d510
    virtual void draw(Canvas& canvas);
    // OnInput of the control's class (TBHotspot 0x433540, TBIToggleButton 0x44aea0, TBIPushButton 0x44af70);
    // `in` bit 0: the mouse is over it; result bits 0x100 busy, 0x200 released
    int input(int in);
    int input_push(int in);  // TBIPushButton::OnInput

    Page& page;
};

class Page {
public:
    // Builds the controls of the page file `name` (e.g. "MainMenu.tbi").
    // With `to_origin` the controls move so that the page starts at 0,0 (LoadInterface flag 2).
    Page(Resources& resources, const std::string& name, bool to_origin = true);
    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }

    const Anim* anim() const { return anim_; }
    int width() const { return width_; }
    int height() const { return height_; }
    Resources& resources() { return resources_; }
    std::vector<std::unique_ptr<Control>>& controls() { return controls_; }
    Control* find(int id);

    // Every control in the order of the ids, PressControl (0x433300) for the whole page.
    void draw(Canvas& canvas);
    // SetButtonFrame, 0x43daa0: frame `n` of the control's run; returns the one before.
    int set_frame(int id, int n);

    // UpdateDialogs, 0x433000: one step of input for the controls, highest id first.
    void step(const MouseState& state);
    // ClickControl, 0x433240: the control's handler or class sees `input`, a release goes to `on_release`.
    int click_control(int id, int input);
    // What a release without a handler of its own does (TBHotspot::OnRelease sends the page's window a message).
    std::function<int(int id, int input)> on_command;

    MouseState mouse;
    Control* active = nullptr;       // g_activeButton: the button that holds the mouse
    bool pressed_on_active = false;  // g_unk0x010dfa50

private:
    void click_following(int id);  // ClickFollowingControls, 0x4332b0
    Resources& resources_;
    const Anim* anim_ = nullptr;
    std::vector<std::unique_ptr<Control>> controls_;
    int width_ = 0;
    int height_ = 0;
    bool ok_ = false;
    std::string error_;
};

}  // namespace funk::ui
