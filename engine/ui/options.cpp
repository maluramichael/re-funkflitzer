#include "ui/options.h"

#include <algorithm>
#include <utility>

#include "ui/text.h"
#include "ui/widgets.h"

namespace funk::ui {

PrefsPage::PrefsPage(Resources& resources, Session& session, const std::string& page, const Buttons& buttons)
    : Menu(resources, page), session_(session), buttons_(buttons) {}

void PrefsPage::choice(const std::vector<int>& ids, int Prefs::* value, int offset) {
    for (const int id : ids) {
        Control* c = page().find(id);
        if (c == nullptr) continue;
        c->on_change = [this, ids, value, offset](Control& b, int in) {
            // the laps count from 1, their choices from 0 (OnLapCount, 0x42dbc0)
            int chosen = std::clamp(session_.prefs.*value - offset, 0, static_cast<int>(ids.size()) - 1);
            const int out = choice_input(b, in, ids, chosen, page().mouse.buttons);
            session_.prefs.*value = chosen + offset;
            return out;
        };
        c->on_change(*c, 0);
    }
}

void PrefsPage::slider(int id, int Prefs::* value, int max) {
    Control* c = page().find(id);
    if (c == nullptr) return;
    c->flags |= kFlagTick | kFlagFollow;
    c->on_change = [this, value, max](Control& b, int in) {
        int& v = session_.prefs.*value;
        if ((in & 1) && (page().mouse.buttons & 3) && b.width > 0)
            v = std::clamp((page().mouse.x - b.x) * (max + 1) / b.width, 0, max);
        const int count = static_cast<int>(b.frame_count);
        int frame = count > 0 ? v * count / max : 0;
        if (frame <= 0) {
            v = 0;
            frame = 0;
        } else if (frame >= count - 1) {
            v = max;
            frame = count - 1;
        }
        b.frame = b.first_frame + static_cast<unsigned>(frame);
        b.redraw = 1;
        return in;
    };
    c->on_change(*c, 0);
}

// OnRacePrefs (0x42dbf0), OnSoundPrefs (0x42de10), OnGraphicsPrefs (0x42e090)
int PrefsPage::on_command(int id, int input) {
    if (id == 0) return input;
    if (id == buttons_.controls) {
        request_ = {Go::kOpen, 0, 0, "prefs_controls.tbi", ""};
    } else if (id == buttons_.race) {
        request_ = {Go::kOpen, 0, 0, "prefs_race.tbi", ""};
    } else if (id == buttons_.graphics) {
        request_ = {Go::kOpen, 0, 0, "prefs_graphics.tbi", ""};
    } else if (id == buttons_.sound) {
        request_ = {Go::kOpen, 0, 0, "prefs_sounds.tbi", ""};
    } else if (id == buttons_.save) {  // SaveCurrentSettings
        request_ = {Go::kPrefsDone, 1, 0, "", ""};
    } else if (id == -1 || id == buttons_.cancel) {  // LoadCurrentSettings
        request_ = {Go::kPrefsDone, 0, 0, "", ""};
    } else if (id == buttons_.defaults) {
        session_.prefs = Prefs{};
        for (auto& c : page().controls()) {
            if (c->on_change) c->on_change(*c, 0);
        }
    }
    return input;
}

namespace {

constexpr int kStepMs = 16;
// the fields of the controls and the control each one binds (SetupControlPrefs, OnControlPrefs)
constexpr std::pair<int, int> kFields[] = {{0x4c1, 1}, {0x4c4, 2}, {0x4c2, 3}, {0x4c3, 4}, {0x4c5, 9}};
// g_reservedKeys (0x00463434): F1 to F15, Escape and Pause are never bound
bool reserved(int vk) {
    return (vk >= 0x70 && vk <= 0x7e) || vk == 0x1b || vk == 0x13;
}

}  // namespace

ControlPrefs::ControlPrefs(Resources& resources, Session& session)
    : PrefsPage(resources, session, "prefs_controls.tbi", {0, 0x4b4, 0x4b1, 0x4b2, 0x4bf, 0x4be, 0x4bd}) {
    if (!ok()) return;
    font_ = resources.font("calculator.tbf");
    for (const auto& [id, control] : kFields) {
        Control* c = page().find(id);
        if (c == nullptr) continue;
        // DrawBindingField, 0x42a4b0: a stippled box, its frame and the name of the key in the middle
        c->on_draw = [this, control = control](Control& b, Canvas& canvas) {
            canvas.stipple_rect(b.x, b.y, b.width, b.height, 0x1d);
            canvas.draw_line(b.x, b.y, b.x + b.width - 1, b.y, 0xb9);
            canvas.draw_line(b.x, b.y + b.height - 1, b.x + b.width - 1, b.y + b.height - 1, 0xb9);
            canvas.draw_line(b.x, b.y, b.x, b.y + b.height - 1, 0xb9);
            canvas.draw_line(b.x + b.width - 1, b.y, b.x + b.width - 1, b.y + b.height - 1, 0xb9);
            std::string text;
            if (capture_ == &b)
                text = blink_ ? "???" : "";
            else
                text = german_binding_text(binding_text(keys_of(control)));
            if (font_ == nullptr || text.empty()) return;
            const int color = canvas.color;
            canvas.color = 0xf4;
            draw_string(canvas, *font_, text, b.x + (b.width - font_->text_width(text)) / 2,
                        b.y + (b.height - font_->text_height(text)) / 2);
            canvas.color = color;
        };
        // OnBindingField, 0x42aab0: the press itself is the command
        c->on_change = [this](Control&, int in) { return (in & 1) && (page().mouse.buttons & 6) ? in | 0x300 : in; };
    }
    // the player: OnPlayerButton (0x42ac10) on g_playerChoices
    const std::vector<int> players = {0x4b5, 0x4b6};
    for (const int id : players) {
        if (Control* c = page().find(id)) {
            c->on_change = [this, players](Control& b, int in) {
                const int before = player_;
                const int out = choice_input(b, in, players, player_, page().mouse.buttons);
                if (player_ != before) {  // the fields show the keys of the other player
                    for (const auto& field : kFields) {
                        if (Control* f = page().find(field.first)) f->redraw = 1;
                    }
                }
                return out;
            };
            c->on_change(*c, 0);
        }
    }
    // the device: always the keyboard (OnDeviceButton, 0x42ab70, on g_deviceChoices)
    const std::vector<int> devices = {0x4b7, 0x4b8, 0x4b9};
    for (const int id : devices) {
        if (Control* c = page().find(id)) {
            c->on_change = [devices](Control& b, int in) {
                int device = 0;
                return choice_input(b, in, devices, device, 0);
            };
            c->on_change(*c, 0);
        }
    }
    // SelectDevice (0x42aad0) for the keyboard: the switches of a gamepad and its tuning are hidden
    for (const int id : {0x4bb, 0x4bc, 0x4ba}) {
        if (Control* c = page().find(id)) c->flags |= kFlagHidden | kFlagPassive;
    }
    // the keys as they are held: DrawSteering (0x42a720), DrawAccelerateBar and DrawBrakeBar (0x42a6e0, DrawControlBar
    // 0x42a320), DrawActionLamp (0x42a820); the keyboard is digital, a control is 0 or 1
    const auto held = [this](int control) {
        return session_.key_down && KeyBindings::down(keys_of(control), session_.key_down) ? 1 : 0;
    };
    if (Control* steering = page().find(0x4c0)) {
        steering->on_draw = [held](Control& b, Canvas& canvas) {
            int value = held(4);
            if (held(3) > value) value = -held(3);
            const int half = static_cast<int>(b.frame_count) / 2;
            b.frame = b.first_frame +
                      static_cast<unsigned>(std::clamp(half * value + half, 0, static_cast<int>(b.frame_count) - 1));
            b.draw(canvas);
        };
    }
    for (const auto& [id, control] : {std::pair<int, int>{0x4c6, 2}, {0x4c7, 1}}) {
        if (Control* bar = page().find(id)) {
            bar->on_draw = [held, control = control](Control& b, Canvas& canvas) {
                const int level = std::clamp(b.height * held(control), 0, b.height - 1);
                const int rest = b.height - level - 1;
                canvas.stipple_rect(b.x, b.y, b.width, b.height, 0x1d);
                canvas.stipple_rect(b.x, b.y + rest, b.width, b.height - rest, 0xa9);
                canvas.draw_line(b.x, b.y, b.x + b.width - 1, b.y, 0xb9);
                canvas.draw_line(b.x + b.width - 1, b.y, b.x + b.width - 1, b.y + b.height - 1, 0xb9);
                canvas.draw_line(b.x, b.y + b.height - 1, b.x + b.width - 1, b.y + b.height - 1, 0xb9);
                canvas.draw_line(b.x, b.y, b.x, b.y + b.height - 1, 0xb9);
            };
        }
    }
    if (Control* lamp = page().find(0x4c8)) {
        lamp->on_draw = [held](Control& b, Canvas& canvas) {
            b.frame = b.first_frame + static_cast<unsigned>(held(9));
            b.draw(canvas);
        };
    }
    page().set_frame(0x4c9, 0);
    page().set_frame(0x4b3, 3);
    if (Control* tab = page().find(0x4b3)) tab->flags |= kFlagNoClick;
    open();
}

std::vector<int>& ControlPrefs::keys_of(int control) {
    KeyBindings& k = session_.keys[static_cast<std::size_t>(player_)];
    switch (control) {
        case 1:
            return k.accelerate;
        case 2:
            return k.brake;
        case 3:
            return k.turn_left;
        case 4:
            return k.turn_right;
        default:
            return k.fire;
    }
}

int ControlPrefs::on_command(int id, int input) {
    for (const auto& [field, control] : kFields) {
        if (id != field) continue;
        // CaptureBinding (0x42ad20) and BindingCapture::Start (0x429ee0)
        Control* c = page().find(id);
        if (capture_ == nullptr && c != nullptr) {
            capture_ = c;
            control_ = control;
            keys_of(control).clear();
            steps_left_ = 5000 / kStepMs;
            blink_steps_ = 333 / kStepMs;
            blink_ = true;
            c->redraw = 1;
        }
        return input;
    }
    if (capture_ != nullptr) finish();
    return PrefsPage::on_command(id, input);
}

// BindingCapture::OnInput, 0x42a150: the time runs out, the field blinks
void ControlPrefs::step(const MouseState& state) {
    PrefsPage::step(state);
    if (capture_ == nullptr) return;
    if (--steps_left_ <= 0) {
        keys_of(control_).clear();
        finish();
        return;
    }
    if (--blink_steps_ <= 0) {
        blink_ = !blink_;
        blink_steps_ = 333 / kStepMs;
        capture_->redraw = 1;
    }
}

// The key of the field. The original also takes a chord of a modifier and a key ("Control 1") by waiting for the
// release; the menus get no releases, so Shift and Control are bound alone. A chord still works from control<n>.ini.
void ControlPrefs::key(int vk, int, bool, bool) {
    if (capture_ == nullptr || vk == 0 || reserved(vk) || key_name(vk).empty()) return;
    keys_of(control_) = {vk};
    finish();
}

// BindingCapture::Finish, 0x429ff0: the key leaves every other control of both players
void ControlPrefs::finish() {
    const std::string text = binding_text(keys_of(control_));
    if (!text.empty()) {
        const int player = player_;
        for (int p = 0; p < 2; p++) {
            player_ = p;
            for (const auto& [field, control] : kFields) {
                if ((p != player || control != control_) && binding_text(keys_of(control)) == text)
                    keys_of(control).clear();
            }
        }
        player_ = player;
    }
    capture_->redraw = 1;
    capture_ = nullptr;
    control_ = 0;
    for (const auto& [field, control] : kFields) {
        if (Control* c = page().find(field)) c->redraw = 1;
    }
}

RacePrefs::RacePrefs(Resources& resources, Session& session)
    : PrefsPage(resources, session, "prefs_race.tbi", {0x57b, 0, 0x57a, 0x59d, 0x59c, 0x59b, 0x59a}) {
    if (!ok()) return;
    choice({0x57e, 0x57f}, &Prefs::power_ups);                              // g_powerUpChoices
    choice({0x59f, 0x59e}, &Prefs::computer_opponents_m);                   // g_opponentKindChoices
    choice({0x5a3, 0x5a1, 0x5a0, 0x5a2, 0x5a4}, &Prefs::computer_vehicle);  // g_computerVehicleChoices
    choice({0x580, 0x581, 0x582, 0x583}, &Prefs::computer_opponents);       // g_opponentCountChoices
    choice({0x584, 0x58f}, &Prefs::race_type);                              // g_raceTypeChoices
    choice({0x585, 0x586, 0x587, 0x588, 0x589, 0x58a, 0x58b, 0x58c, 0x58d, 0x58e}, &Prefs::race_length, 1);
    page().set_frame(0x579, 3);  // the tab of the page itself
    if (Control* tab = page().find(0x579)) tab->flags |= kFlagNoClick;
    open();
}

SoundPrefs::SoundPrefs(Resources& resources, Session& session)
    : PrefsPage(resources, session, "prefs_sounds.tbi", {0x5de, 0x5dd, 0x5df, 0, 0x5e3, 0x5e2, 0x5e1}) {
    if (!ok()) return;
    slider(0x5e4, &Prefs::engine_volume, 100);
    slider(0x5e6, &Prefs::announcer_volume, 100);
    slider(0x5e7, &Prefs::sound_volume, 100);
    slider(0x5e8, &Prefs::music_volume, 100);
    page().set_frame(0x5e0, 3);
    if (Control* tab = page().find(0x5e0)) tab->flags |= kFlagNoClick;
    open();
}

GraphicsPrefs::GraphicsPrefs(Resources& resources, Session& session)
    : PrefsPage(resources, session, "prefs_graphics.tbi", {0x516, 0x515, 0, 0x517, 0x524, 0x523, 0x522}) {
    if (!ok()) return;
    choice({0x521, 0x520}, &Prefs::show_names);  // g_nameChoices
    choice({0x51a, 0x519}, &Prefs::ambient);     // g_unk0x00463544
    // the resolution of the original (640x480, 800x600, 1024x768) is kept for the file only: the engine draws at the
    // size of the window
    static const int kResolutions[3] = {0x1e00280, 0x2580320, 0x3000400};
    const std::vector<int> ids = {0x51d, 0x51e, 0x51f};
    for (const int id : ids) {
        Control* c = page().find(id);
        if (c == nullptr) continue;
        c->on_change = [this, ids](Control& b, int in) {  // OnResolution, 0x42e020
            int index = 1;
            for (int i = 0; i < 3; i++) {
                if (kResolutions[i] == session_.prefs.resolution) index = i;
            }
            const int out = choice_input(b, in, ids, index, page().mouse.buttons);
            session_.prefs.resolution = kResolutions[index];
            return out;
        };
        c->on_change(*c, 0);
    }
    slider(0x525, &Prefs::gamma, 100);
    page().set_frame(0x518, 3);
    if (Control* tab = page().find(0x518)) tab->flags |= kFlagNoClick;
    open();
}

}  // namespace funk::ui
