#include "ui/key_fields.h"

#include <utility>

#include "ui/text.h"

namespace funk::ui {

namespace {
constexpr int kStepMs = 16;
constexpr int kControls[] = {1, 2, 3, 4, 9};

// g_modifierKeys (0x463430): Shift, Control and Alt may be the first key of a chord
bool is_modifier(int vk) {
    return vk >= 0x10 && vk <= 0x12;
}
}  // namespace

std::vector<int>& keys_of(KeyBindings& keys, int control) {
    switch (control) {
        case 1:
            return keys.accelerate;
        case 2:
            return keys.brake;
        case 3:
            return keys.turn_left;
        case 4:
            return keys.turn_right;
        default:
            return keys.fire;
    }
}

void KeyFields::attach(Page& page, std::vector<Field> fields, const TbFont* font, const Colors& colors, bool can_bind) {
    page_ = &page;
    fields_ = std::move(fields);
    font_ = font;
    colors_ = colors;
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        Control* c = page.find(fields_[i].id);
        if (c == nullptr) continue;
        c->on_draw = [this, i](Control& box, Canvas& canvas) { draw(fields_[i], box, canvas); };
        if (!can_bind) continue;
        c->flags &= ~static_cast<std::uint32_t>(kFlagNoClick);
        // OnBindingField, 0x42aab0: the press itself is the command
        c->on_change = [this](Control&, int in) { return (in & 1) && (page_->mouse.buttons & 6) ? in | 0x300 : in; };
    }
}

// A box, its frame and the name of the key in the middle
void KeyFields::draw(const Field& field, const Control& box, Canvas& canvas) {
    canvas.fill_rect(box.x, box.y, box.width, box.height, colors_.fill);
    canvas.frame_rect(box.x, box.y, box.width, box.height, colors_.frame);
    std::string text;
    if (capture_ == &box)
        text = blink_ ? "???" : "";
    else
        text = german_binding_text(binding_text(keys(field)));
    if (font_ == nullptr || text.empty()) return;
    const int color = canvas.color;
    canvas.color = colors_.text;
    draw_string(canvas, *font_, text, box.x + (box.width - font_->text_width(text)) / 2,
                box.y + (box.height - font_->text_height(text)) / 2);
    canvas.color = color;
}

void KeyFields::redraw() {
    for (const Field& f : fields_) {
        if (Control* c = page_->find(f.id)) c->redraw = 1;
    }
}

void KeyFields::show_player(int player) {
    for (Field& f : fields_) f.player = player;
    redraw();
}

bool KeyFields::start(int id) {
    for (const Field& f : fields_) {
        if (f.id != id) continue;
        Control* c = page_->find(id);
        if (capture_ == nullptr && c != nullptr) {  // BindingCapture::Start, 0x429ee0
            capture_ = c;
            waiting_ = f;
            keys(f).clear();
            steps_left_ = 5000 / kStepMs;
            blink_steps_ = 333 / kStepMs;
            blink_ = true;
            c->redraw = 1;
        }
        return true;
    }
    return false;
}

// BindingCapture::OnInput, 0x42a150
void KeyFields::step() {
    if (capture_ == nullptr) return;
    if (--steps_left_ <= 0) {
        keys(waiting_).clear();  // a modifier that still waits is not bound either
        finish();
        return;
    }
    if (--blink_steps_ <= 0) {
        blink_ = !blink_;
        blink_steps_ = 333 / kStepMs;
        capture_->redraw = 1;
    }
}

// While the field waits, its keys are empty or the one modifier that was pressed first.
void KeyFields::key(int vk) {
    if (capture_ == nullptr || vk == 0 || reserved_key(vk) || key_name(vk).empty()) return;
    std::vector<int>& bound = keys(waiting_);
    if (!bound.empty() && bound.front() == vk) return;  // the modifier repeats
    const bool wait = bound.empty() && is_modifier(vk);
    bound.push_back(vk);
    if (!wait) finish();
}

void KeyFields::key_up(int vk) {
    if (capture_ == nullptr) return;
    const std::vector<int>& bound = keys(waiting_);
    if (!bound.empty() && bound.front() == vk) finish();
}

void KeyFields::finish() {
    if (capture_ == nullptr) return;
    const std::string text = binding_text(keys(waiting_));
    if (!text.empty()) {
        for (int player = 0; player < 2; ++player) {
            for (const int control : kControls) {
                if (player == waiting_.player && control == waiting_.control) continue;
                std::vector<int>& other = keys_of(session_.keys[static_cast<std::size_t>(player)], control);
                if (binding_text(other) == text) other.clear();
            }
        }
    }
    capture_ = nullptr;
    redraw();
}

}  // namespace funk::ui
