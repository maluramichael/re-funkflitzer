#include "ui/widgets.h"

#include <algorithm>

#include "ui/text.h"

namespace funk::ui {

// 0x0042d7d0
int choice_input(Control& button, int event, const std::vector<int>& choices, int& value, int mouse_buttons) {
    bool clicked = false;
    if ((event & 1) && (mouse_buttons & 6)) {
        for (std::size_t i = 0; i < choices.size(); ++i) {
            if (button.id == choices[i]) {
                clicked = true;
                value = static_cast<int>(i);
                break;
            }
        }
    }
    const unsigned frame = button.frame;
    if (button.id == choices[static_cast<std::size_t>(value)]) {
        if (!clicked)
            button.frame = button.first_frame + 3;
        else if (frame < button.first_frame + 3)
            button.frame = frame + 1;
    } else if (event & 1) {
        button.frame = button.first_frame + 1;
    } else {
        button.frame = button.first_frame;
    }
    if (button.frame != frame) button.redraw = 1;
    return event;
}

int EditField::width_of(int from, int to) const {
    if (font == nullptr || to <= from) return 0;
    return font->text_width(text.substr(static_cast<std::size_t>(from), static_cast<std::size_t>(to - from)), -1, true);
}

// 0x00406e80
int EditField::char_x(const Control&, int index) const {
    return margin_x + width_of(first_char_, index);
}

// 0x00406ed0
int EditField::last_visible(const Control& control) const {
    int i = first_char_;
    while (i < static_cast<int>(text.size()) && char_x(control, i + 1) <= control.width - margin_x) ++i;
    return i;
}

// 0x00406f10
int EditField::char_at(const Control& control, int x) const {
    int left = char_x(control, first_char_);
    int i = first_char_;
    while (i < static_cast<int>(text.size())) {
        const int right = char_x(control, i + 1);
        if ((right + left) / 2 >= x) break;
        if (right > control.width - margin_x) return i;
        ++i;
        left = right;
    }
    return i;
}

// 0x00406f70
void EditField::scroll_to_cursor(const Control& control) {
    if (flags & 0x100) {
        if (cursor_ < first_char_) first_char_ = cursor_;
        while (cursor_ > last_visible(control) && first_char_ < static_cast<int>(text.size())) ++first_char_;
    } else {
        while (cursor_ > last_visible(control)) --cursor_;
    }
}

// 0x00406e40
void EditField::draw_range(Canvas& canvas, int from, int to, int x, int y, int color) const {
    canvas.color = color;
    if (font != nullptr && to > from) {
        draw_string(canvas, *font, text.substr(static_cast<std::size_t>(from), static_cast<std::size_t>(to - from)), x,
                    y);
    }
}

// 0x00406a80
void EditField::draw(const Control& control, Canvas& canvas) const {
    if (control.flags & kFlagHidden) return;
    const unsigned mode = canvas.mode;
    canvas.mode |= 8;
    if (back_color >= 0) canvas.fill_rect(control.x, control.y, control.width, control.height, back_color);
    if (font != nullptr && (flags & 1)) {
        const int first = (flags & 0x100) ? first_char_ : 0;
        const int last = [&] {
            int i = first;
            while (i < static_cast<int>(text.size()) && margin_x + width_of(first, i + 1) <= control.width - margin_x)
                ++i;
            return i;
        }();
        const int x = control.x + margin_x, y = control.y + margin_y;
        auto x_of = [&](int index) { return margin_x + width_of(first, index); };
        if (sel_start_ != cursor_) {
            const int from = std::max(std::min(sel_start_, cursor_), first);
            const int to = std::min(std::max(sel_start_, cursor_), last);
            if (sel_back_color >= 0) {
                canvas.fill_rect(x_of(from) + control.x, y, x_of(to) - x_of(from), font->text_height(text, -1),
                                 sel_back_color);
            }
            draw_range(canvas, first, from, x, y, text_color);
            draw_range(canvas, from, to, x_of(from) + control.x, y, sel_text_color >= 0 ? sel_text_color : text_color);
            draw_range(canvas, to, last, x_of(to) + control.x, y, text_color);
        } else {
            draw_range(canvas, first, last, x, y, text_color);
        }
        if (active && blink_ticks_ * 16 % 1000 < 500) {
            canvas.color = cursor_color >= 0 ? cursor_color : text_color;
            draw_string(canvas, *font, "|", control.x - font->glyphs['|'].advance / 2 + x_of(cursor_), y);
        }
    }
    canvas.mode = mode;
}

void EditField::tick() {
    if (active) ++blink_ticks_;
}

// 0x00407670, the part that follows the mouse
void EditField::click(const Control& control, int mouse_x, bool pressed) {
    if (!(flags & 1)) return;
    if (pressed) {
        active = true;
        blink_ticks_ = 0;
        sel_start_ = cursor_ = char_at(control, mouse_x - control.x);
    }
}

// 0x00406ff0: the path of a typed character is read from the machine code; the other keys do what an edit field does
void EditField::key(const Control& control, int vk, int ch, bool shift, bool ctrl) {
    const int length = static_cast<int>(text.size());
    const int from = std::min(sel_start_, cursor_), to = std::max(sel_start_, cursor_);
    auto collapse = [&](int at) { sel_start_ = cursor_ = at; };
    auto extend = [&](int at) {
        if (!shift) sel_start_ = at;
        cursor_ = at;
    };
    blink_ticks_ = 0;
    if (ch >= 0x20 && ch < 0x100 && !ctrl) {
        if (length >= max_length - 1 && from >= to) return;
        std::string next = text;
        next.replace(static_cast<std::size_t>(from), static_cast<std::size_t>(to - from), 1, static_cast<char>(ch));
        if (font != nullptr && !(flags & 0x100) && control.width - margin_x - font->text_width(next, -1, true) < 0) {
            return;  // does not fit
        }
        text = next;
        collapse(from + 1);
        scroll_to_cursor(control);
        return;
    }
    switch (vk) {
        case 0x08:  // back space
            if (to > from) {
                text.erase(static_cast<std::size_t>(from), static_cast<std::size_t>(to - from));
                collapse(from);
            } else if (from > 0) {
                text.erase(static_cast<std::size_t>(from - 1), 1);
                collapse(from - 1);
            }
            break;
        case 0x2e:  // delete
            if (to > from) {
                text.erase(static_cast<std::size_t>(from), static_cast<std::size_t>(to - from));
                collapse(from);
            } else if (from < length)
                text.erase(static_cast<std::size_t>(from), 1);
            break;
        case 0x25:
            extend(ctrl ? 0 : std::max(cursor_ - 1, 0));
            break;
        case 0x27:
            extend(std::min(cursor_ + 1, length));
            break;
        case 0x24:
            extend(0);
            break;
        case 0x23:
            extend(length);
            break;
        default:
            return;
    }
    scroll_to_cursor(control);
}

}  // namespace funk::ui
