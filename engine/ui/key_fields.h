#pragma once
// The fields of a page that show what a control of the race is bound to and wait for a new key, mouse button or mouse
// axis, whichever device the player has: DrawBindingField (0x42a4b0) and BindingCapture (src/menus/controlprefs.cpp).
#include <string>
#include <vector>

#include "data/tbfont.h"
#include "flow/session.h"
#include "platform/input.h"
#include "ui/page.h"

namespace funk::ui {

class KeyFields {
public:
    struct Field {
        int id = 0;  // the control of the page
        DriveControl control = DriveControl::kAccelerate;
        int player = 0;  // 0 or 1
    };
    struct Colors {  // palette indices
        int fill, frame, text;
    };
    explicit KeyFields(Session& session) : session_(session) {}

    // Draws the fields and, with `can_bind`, makes a press on one its command, which goes to `start`.
    void attach(Page& page, std::vector<Field> fields, const TbFont* font, const Colors& colors, bool can_bind);
    // All fields show the bindings of this player from now on.
    void show_player(int player);
    // CaptureBinding (0x42ad20): the field `id` waits five seconds for its device. false if it is no field.
    bool start(int id);
    bool waits_for_key() const { return capture_ != nullptr && bindings(waiting_).device == kKeyboardDevice; }
    bool waits_for_mouse() const { return capture_ != nullptr && uses_mouse(waiting_); }
    bool waits_for_joystick() const { return capture_ != nullptr && bindings(waiting_).device >= kFirstJoystick; }
    // One step of time: the field blinks, the time runs out.
    void step();
    // A key went down (BindingCapture::OnInput, 0x42a150): it goes to the waiting field and leaves every other control
    // of both players. After Shift, Control or Alt the field waits on: a second key makes the chord.
    void key(int vk);
    // A key went up: a modifier that still waits is bound alone.
    void key_up(int vk);
    // The mouse while a field waits for it: more than 10 pixels bind the axis they went along. A button waits for its
    // release, which binds it alone, or for a second button or an axis, which makes a chord.
    void mouse(const WindowInput& input);
    // BindingCapture::Finish, 0x429ff0
    void finish();

private:
    ControlBindings& bindings(const Field& field) const {
        return session_.bindings[static_cast<std::size_t>(field.player)];
    }
    std::string& words(const Field& field) const { return bindings(field).active_words(field.control); }
    bool uses_mouse(const Field& field) const { return bindings(field).device == kMouseDevice; }
    // The input `name` of the device went down: it is bound, or waits as the first of a chord.
    void bind(const std::string& name);
    void draw(const Field& field, const Control& box, Canvas& canvas);
    // The joystick while a field waits for it, once per step. As the original: axes that are off centre when the
    // waiting starts are left out, then above 0.1 they bind; so do the hat and a button that goes down, the button
    // on its release (or with a second input as a chord).
    void joystick(const JoystickState& state);
    // What the joystick of the waiting field holds as the waiting starts.
    void note_joystick();
    void redraw();

    Session& session_;
    Page* page_ = nullptr;
    std::vector<Field> fields_;
    const TbFont* font_ = nullptr;
    Colors colors_{};
    Control* capture_ = nullptr;  // BindingCapture::m_button
    Field waiting_{};             // what capture_ binds
    int steps_left_ = 0;          // m_timeout: five seconds
    int blink_steps_ = 0;         // m_blinkTime: a third of a second
    bool blink_ = false;
    int moved_x_ = 0, moved_y_ = 0;  // of the mouse while the field waits, pixels
    unsigned ignored_axes_ = 0;      // BindingCapture::m_activeAxes, bit per axis
    unsigned last_buttons_ = 0;      // of the joystick in the step before
};

}  // namespace funk::ui
