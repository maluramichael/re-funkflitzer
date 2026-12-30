#include "ui/key_fields.h"

#include <array>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <utility>

#include "ui/text.h"

namespace funk::ui {

namespace {
constexpr int kStepMs = 16;
// MoveAxis (0x0044d7e0) moves an axis by 0.01 a pixel, AddBinding (0x0044fca0) takes it above 0.1 (g_axisDeadZone)
constexpr int kAxisPixels = 10;
constexpr float kAxisDeadZone = 0.1f;

// NeedsRelease (0x0042a2d0): buttons and Shift, Control and Alt (g_modifierKeys, 0x463430) may be the first of a chord
bool needs_release(const Binding& binding) {
    if (binding.type == Binding::Type::kButton) return true;
    return binding.type == Binding::Type::kKey && binding.code >= 0x10 && binding.code <= 0x12;
}
}  // namespace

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
        // OnBindingField, 0x42aab0: the press itself is the command. With the mouse as the device the original gives no
        // command, so its mouse bindings cannot be changed; only original mode keeps that.
        c->on_change = [this, i](Control&, int in) {
            if (session_.original && uses_mouse(fields_[i])) return in;
            return (in & 1) && (page_->mouse.buttons & 6) ? in | 0x300 : in;
        };
    }
}

// A box, its frame and what is bound in the middle
void KeyFields::draw(const Field& field, const Control& box, Canvas& canvas) {
    canvas.fill_rect(box.x, box.y, box.width, box.height, colors_.fill);
    canvas.frame_rect(box.x, box.y, box.width, box.height, colors_.frame);
    std::string text;
    if (capture_ == &box)
        text = blink_ ? "???" : "";
    else
        text = german_binding_text(binding_text(bindings(field).device, words(field)));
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
            words(f).clear();
            moved_x_ = moved_y_ = 0;
            ignored_axes_ = last_buttons_ = 0;
            if (waits_for_joystick() && session_.joystick) {
                const JoystickState state = session_.joystick(bindings(f).device - kFirstJoystick);
                for (std::size_t i = 0; i < state.axis.size(); ++i) {
                    if (std::fabs(state.axis[i]) > kAxisDeadZone) ignored_axes_ |= 1u << i;
                }
                last_buttons_ = state.buttons;
            }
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
        words(waiting_).clear();  // a modifier or button that still waits is not bound either
        finish();
        return;
    }
    if (--blink_steps_ <= 0) {
        blink_ = !blink_;
        blink_steps_ = 333 / kStepMs;
        capture_->redraw = 1;
    }
    if (waits_for_joystick() && session_.joystick)
        joystick(session_.joystick(bindings(waiting_).device - kFirstJoystick));
}

void KeyFields::joystick(const JoystickState& state) {
    const unsigned pressed = state.buttons & ~last_buttons_;
    const unsigned released = last_buttons_ & ~state.buttons;
    last_buttons_ = state.buttons;
    for (std::size_t i = 0; i < state.axis.size() && waits_for_joystick(); ++i) {
        if ((ignored_axes_ & (1u << i)) || std::fabs(state.axis[i]) <= kAxisDeadZone) continue;
        bind(binding_name({Binding::Type::kAxis, static_cast<int>(i), state.axis[i] > 0 ? 1 : -1}));
    }
    if (waits_for_joystick() && state.hat != 0) bind(binding_name({Binding::Type::kHat, state.hat, 1}));
    for (int i = 0; i < 8 && waits_for_joystick(); ++i) {
        const std::string name = binding_name({Binding::Type::kButton, i, 1});
        if (pressed & (1u << i)) bind(name);
        if ((released & (1u << i)) && waits_for_joystick() && words(waiting_) == name) finish();
    }
}

// While the field waits, its words are empty or the one modifier or button that was pressed first.
void KeyFields::bind(const std::string& name) {
    const std::optional<Binding> binding = parse_binding(bindings(waiting_).device, name);
    if (!binding) return;
    std::string& bound = words(waiting_);
    if (bound == name) return;  // the modifier repeats
    const bool wait = bound.empty() && needs_release(*binding);
    if (!bound.empty()) bound += ' ';
    bound += name;
    if (!wait) finish();
}

void KeyFields::key(int vk) {
    if (!waits_for_key() || vk == 0 || reserved_key(vk) || key_name(vk).empty()) return;
    bind(key_name(vk));
}

void KeyFields::key_up(int vk) {
    if (waits_for_key() && !key_name(vk).empty() && words(waiting_) == key_name(vk)) finish();
}

// The original takes the deflection the stick already has from the menus (it leaves out deflected axes only for
// joysticks, BindingCapture::Start 0x00429ee0), so any movement would bind. Here the movement counts from the start.
void KeyFields::mouse(const WindowInput& input) {
    constexpr std::array<const char*, 2> kButtons{"button1", "button2"};
    const std::array<bool, 2> pressed{input.pressed, input.right_pressed}, held{input.held, input.right_held};
    for (std::size_t i = 0; i < kButtons.size(); ++i) {
        if (!waits_for_mouse()) return;
        if (pressed[i]) {
            bind(kButtons[i]);
            moved_x_ = moved_y_ = 0;
        }
    }
    for (std::size_t i = 0; i < kButtons.size(); ++i) {
        if (waits_for_mouse() && !held[i] && words(waiting_) == kButtons[i]) finish();
    }
    if (!waits_for_mouse() || input.pressed || input.right_pressed) return;
    if (input.held && words(waiting_).empty()) return;  // still the click that opened the field
    moved_x_ += input.mouse_dx;
    moved_y_ += input.mouse_dy;
    const bool across = std::abs(moved_x_) > std::abs(moved_y_);
    const int moved = across ? moved_x_ : moved_y_;
    if (std::abs(moved) > kAxisPixels) bind(std::string(across ? "xaxis" : "yaxis") + (moved > 0 ? '+' : '-'));
}

void KeyFields::finish() {
    if (capture_ == nullptr) return;
    release_elsewhere(session_.bindings, static_cast<std::size_t>(waiting_.player), waiting_.control);
    capture_ = nullptr;
    redraw();
}

}  // namespace funk::ui
