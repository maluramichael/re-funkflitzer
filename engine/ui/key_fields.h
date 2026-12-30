#pragma once
// The fields of a page that show the key of a control of the race and wait for a new one: DrawBindingField (0x42a4b0)
// and BindingCapture (src/menus/controlprefs.cpp). Only the keyboard: the mouse and the joysticks of the original are
// not part of the engine.
#include <vector>

#include "data/tbfont.h"
#include "flow/session.h"
#include "ui/page.h"

namespace funk::ui {

// The keys of a control of the original: 1 accelerate, 2 brake, 3 left, 4 right, 9 fire.
std::vector<int>& keys_of(KeyBindings& keys, int control);

class KeyFields {
public:
    struct Field {
        int id;       // the control of the page
        int control;  // what it binds, see keys_of
        int player;   // 0 or 1
    };
    struct Colors {  // palette indices
        int fill, frame, text;
    };
    explicit KeyFields(Session& session) : session_(session) {}

    // Draws the fields and, with `can_bind`, makes a press on one its command, which goes to `start`.
    void attach(Page& page, std::vector<Field> fields, const TbFont* font, const Colors& colors, bool can_bind);
    // All fields show the keys of this player from now on.
    void show_player(int player);
    // CaptureBinding (0x42ad20): the field `id` waits five seconds for a key. false if it is no field.
    bool start(int id);
    bool waiting() const { return capture_ != nullptr; }
    // One step of time: the field blinks, the time runs out.
    void step();
    // A key went down (BindingCapture::OnInput, 0x42a150): it goes to the waiting field and leaves every other control
    // of both players. After Shift, Control or Alt the field waits on: a second key makes the chord.
    void key(int vk);
    // A key went up: a modifier that still waits is bound alone.
    void key_up(int vk);
    // BindingCapture::Finish, 0x429ff0
    void finish();

private:
    std::vector<int>& keys(const Field& field) {
        return keys_of(session_.keys[static_cast<std::size_t>(field.player)], field.control);
    }
    void draw(const Field& field, const Control& box, Canvas& canvas);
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
};

}  // namespace funk::ui
