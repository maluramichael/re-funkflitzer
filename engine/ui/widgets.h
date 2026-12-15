#pragma once
// Controls the menus share: the choice buttons of a group (OnChoice) and the edit field (MyEditButton).
#include <string>
#include <vector>

#include "data/tbfont.h"
#include "ui/page.h"

namespace funk::ui {

// OnChoice, 0x42d7d0: the handler of a group of buttons of which one is chosen; `choices` are their ids (the group
// ends with the end of the vector), `value` the index of the chosen one. The chosen button shows its fourth frame (it
// runs there when it was just clicked), the others show the second while the mouse is over them.
int choice_input(Control& button, int event, const std::vector<int>& choices, int& value, int mouse_buttons);

// The edit field of the shell (MyEditButton, src/shell/myeditbutton.cpp) with the one line of text it edits.
class EditField {
public:
    // Fields of the original: colours are palette indices, a negative one means "none".
    std::string text;
    int max_length = 12;  // m_maxLength: with the end mark
    const TbFont* font = nullptr;
    unsigned flags = 1;  // m_editFlags: 1 can be edited, 0x100 scrolls
    int text_color = 0;
    int back_color = -1;
    int sel_text_color = -1;
    int sel_back_color = -1;
    int cursor_color = -1;
    int margin_x = 3;
    int margin_y = 0;
    bool active = false;  // holds the mouse and the keys (g_activeButton)

    // MyEditButton::Draw, 0x406a80, after the control drew its own pictures.
    void draw(const Control& control, Canvas& canvas) const;
    // MyEditButton::OnKey, 0x406ff0: `ch` a typed character (0 if none), `key` a virtual key (0 if none).
    void key(const Control& control, int key, int ch, bool shift, bool ctrl);
    // MyEditButton::OnInput, 0x407670 for the mouse: clicking takes the keys and puts the cursor where it was clicked.
    void click(const Control& control, int mouse_x, bool pressed);
    // One step of time: makes the cursor blink (a period of 1000 ms, half of it shown).
    void tick();
    void select_all() {
        sel_start_ = 0;
        cursor_ = static_cast<int>(text.size());
    }

private:
    int char_x(const Control& control, int index) const;                               // GetCharX, 0x406e80
    int last_visible(const Control& control) const;                                    // GetLastVisibleChar, 0x406ed0
    int char_at(const Control& control, int x) const;                                  // GetCharAt, 0x406f10
    void scroll_to_cursor(const Control& control);                                     // ScrollToCursor, 0x406f70
    void draw_range(Canvas& canvas, int from, int to, int x, int y, int color) const;  // 0x406e40
    int width_of(int from, int to) const;

    int first_char_ = 0;
    int sel_start_ = 0;
    int cursor_ = 0;
    int blink_ticks_ = 0;
};

}  // namespace funk::ui
