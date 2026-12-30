#include "ui/options.h"

#include <algorithm>
#include <cmath>
#include <utility>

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
    slider(id, [this, value]() -> int& { return session_.prefs.*value; }, max);
}

void PrefsPage::slider(int id, std::function<int&()> value, int max, std::function<void()> changed) {
    Control* c = page().find(id);
    if (c == nullptr) return;
    c->flags |= kFlagTick | kFlagFollow;
    c->on_change = [this, value = std::move(value), max, changed = std::move(changed)](Control& b, int in) {
        int& v = value();
        const int before = v;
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
        if (changed && v != before) changed();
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
        session_.prefs = Prefs{};  // SetDefaultSettings (0x42ef50) resets the bindings too
        for (std::size_t i = 0; i < session_.bindings.size(); ++i)
            session_.bindings[i] = default_control_bindings(static_cast<int>(i) + 1);
        for (auto& c : page().controls()) {
            if (c->on_change) c->on_change(*c, 0);
        }
    }
    return input;
}

float PrefsPage::value(DriveControl control) const {
    return session_.control_value ? session_.control_value(static_cast<std::size_t>(session_.binding_player), control)
                                  : 0.0f;
}

// DrawControlBar and DrawSteering show what the race reads: with the GamePad switch all or nothing
float PrefsPage::level(DriveControl control) const {
    const float held = value(control);
    if (session_.prefs.game_pad == 0) return held;
    return held > 0.1f ? 1.0f : 0.0f;
}

// The controls as they are held. The original rounds to the nearest pixel and frame (__ftol).
void PrefsPage::show_controls(const Displays& ids) {
    if (Control* steering = page().find(ids.steering)) {  // DrawSteering, 0x42a720
        steering->on_draw = [this](Control& b, Canvas& canvas) {
            const float left = level(DriveControl::kTurnLeft), right = level(DriveControl::kTurnRight);
            const int half = static_cast<int>(b.frame_count) / 2;
            const int turned = static_cast<int>(std::lrint(static_cast<float>(half) * (left > right ? -left : right)));
            b.frame = b.first_frame +
                      static_cast<unsigned>(std::clamp(turned + half, 0, static_cast<int>(b.frame_count) - 1));
            b.draw(canvas);
        };
    }
    // DrawAccelerateBar and DrawBrakeBar (0x42a6e0), DrawControlBar (0x42a320)
    for (const auto& [id, control] :
         {std::pair{ids.brake, DriveControl::kBrake}, {ids.accelerate, DriveControl::kAccelerate}}) {
        Control* bar = page().find(id);
        if (bar == nullptr) continue;
        bar->on_draw = [this, control = control](Control& b, Canvas& canvas) {
            const int height = static_cast<int>(std::lrint(static_cast<float>(b.height) * level(control)));
            const int rest = b.height - std::clamp(height, 0, b.height - 1) - 1;
            canvas.fill_rect(b.x, b.y, b.width, b.height, 0x1d);
            canvas.fill_rect(b.x, b.y + rest, b.width, b.height - rest, 0xa9);
            canvas.frame_rect(b.x, b.y, b.width, b.height, 0xb9);
        };
    }
    if (Control* lamp = page().find(ids.lamp)) {  // DrawActionLamp, 0x42a820
        lamp->on_draw = [this](Control& b, Canvas& canvas) {
            b.frame = b.first_frame + (value(DriveControl::kFire) != 0.0f ? 1u : 0u);
            b.draw(canvas);
        };
    }
}

namespace {

// the fields of the controls and the control each one binds (SetupControlPrefs, OnControlPrefs)
constexpr std::pair<int, DriveControl> kFields[] = {{0x4c1, DriveControl::kAccelerate},
                                                    {0x4c4, DriveControl::kBrake},
                                                    {0x4c2, DriveControl::kTurnLeft},
                                                    {0x4c3, DriveControl::kTurnRight},
                                                    {0x4c5, DriveControl::kFire}};
}  // namespace

ControlPrefs::ControlPrefs(Resources& resources, Session& session)
    : PrefsPage(resources, session, "prefs_controls.tbi", {0, 0x4b4, 0x4b1, 0x4b2, 0x4bf, 0x4be, 0x4bd}),
      fields_(session),
      player_(session.binding_player) {
    if (!ok()) return;
    player_ = 0;  // SelectBindingPlayer(0) in SetupControlPrefs
    std::vector<KeyFields::Field> fields;
    for (const auto& [id, control] : kFields) fields.push_back({id, control, player_});
    fields_.attach(page(), fields, resources.font("calculator.tbf"), {0x1d, 0xb9, 0xf4}, true);
    // the player: OnPlayerButton (0x42ac10) on g_playerChoices
    const std::vector<int> players = {0x4b5, 0x4b6};
    for (const int id : players) {
        if (Control* c = page().find(id)) {
            c->on_change = [this, players](Control& b, int in) {
                const int before = player_;
                const int out = choice_input(b, in, players, player_, page().mouse.buttons);
                if (player_ != before) select_player();
                return out;
            };
            c->on_change(*c, 0);
        }
    }
    // the engine has no force feedback (SelectDevice would show it for Joystick1)
    if (Control* c = page().find(0x4bc)) c->flags |= kFlagHidden | kFlagPassive;
    setup_game_pad_switch();
    select_player();
    setup_device_buttons();
    show_controls({0x4c0, 0x4c6, 0x4c7, 0x4c8});
    page().set_frame(0x4b3, 3);
    if (Control* tab = page().find(0x4b3)) tab->flags |= kFlagNoClick;
    open();
}

// OnDeviceButton (0x42ab70) on g_deviceChoices
void ControlPrefs::setup_device_buttons() {
    // Joystick2 to 4, which only a file names, light no button (OnChoice ends its list with 0)
    const std::vector<int> devices = {0x4b7, 0x4b8, 0x4b9, 0, 0, 0};
    for (const int id : devices) {
        Control* c = page().find(id);
        if (c == nullptr) continue;
        c->on_change = [this, devices](Control& b, int in) {
            int device = bindings().device;
            const int out = choice_input(b, in, devices, device, page().mouse.buttons);
            if (device != bindings().device) select_device(device);
            return out;
        };
        c->on_change(*c, 0);
    }
}

// OnSettingSwitch (0x42ac40): the switch also resets the bindings of the player and keeps the joystick
void ControlPrefs::setup_game_pad_switch() {
    Control* c = page().find(0x4bb);
    if (c == nullptr) return;
    c->on_change = [this](Control& b, int in) {
        if ((in & 1) && (page().mouse.buttons & 6)) {
            in |= 0x300;
            fields_.finish();
            session_.prefs.game_pad = session_.prefs.game_pad == 0 ? 1 : 0;
            bindings() = default_control_bindings(player_ + 1, session_.prefs.game_pad != 0);
            bindings().device = kFirstJoystick;
            fields_.show_player(player_);
        }
        const unsigned frame = b.first_frame + (session_.prefs.game_pad != 0 ? b.frame_count - 1 : 0);
        if (b.frame != frame) {
            b.frame = frame;
            b.redraw = 1;
        }
        return in;
    };
    c->on_change(*c, 0);
}

// SelectDevice (0x42aad0): the GamePad switch and the tuning button only show for Joystick1
void ControlPrefs::select_device(int device) {
    fields_.finish();
    bindings().device = device;
    use_present_device(bindings(), [this](int index) { return session_.joystick_present(index); });
    page().set_frame(0x4c9, bindings().device == kMouseDevice ? 1 : 0);
    for (const int id : {0x4bb, 0x4ba}) {
        Control* c = page().find(id);
        if (c == nullptr) continue;
        constexpr auto kOff = static_cast<std::uint32_t>(kFlagHidden | kFlagPassive);
        c->flags = bindings().device == kFirstJoystick ? c->flags & ~kOff : c->flags | kOff;
        c->redraw = 1;
    }
    fields_.show_player(player_);
}

void ControlPrefs::select_player() {
    select_device(bindings().device);
}

int ControlPrefs::on_command(int id, int input) {
    if (fields_.start(id)) return input;
    fields_.finish();
    if (id == 0x4ba) {  // OpenTuningPrefs
        request_ = {Go::kOpen, 0, 0, "prefs_tuning.tbi", ""};
        return input;
    }
    const int out = PrefsPage::on_command(id, input);
    if (id == buttons_.defaults) select_player();
    return out;
}

void ControlPrefs::step(const MouseState& state) {
    PrefsPage::step(state);
    fields_.step();
}

void ControlPrefs::key(int vk, int, bool, bool) {
    fields_.key(vk);
}

void ControlPrefs::key_up(int vk) {
    fields_.key_up(vk);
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

// SetupTuningPrefs (0x42aed0), OnTuningPrefs (0x42b170)
TuningPrefs::TuningPrefs(Resources& resources, Session& session)
    : PrefsPage(resources, session, "prefs_tuning.tbi", {0, 0, 0, 0, 0, 0, 0}) {
    if (!ok()) return;
    show_controls({0x642, 0x649, 0x64a, 0x64b});
    // the dead spot and the range of accelerate, brake and steering (OnAccelerateDeadZone 0x42b030 and the others)
    const auto tuned = [this](int dead_spot_id, int range_id, std::size_t control) {
        slider(dead_spot_id, [this, control]() -> int& { return session_.prefs.tuning[control].dead_spot; }, 100);
        slider(range_id, [this, control]() -> int& { return session_.prefs.tuning[control].range; }, 100);
    };
    tuned(0x643, 0x645, 0);
    tuned(0x647, 0x648, 1);
    // left and right share one slider and the right one takes the value of the left one
    slider(
        0x644, [this]() -> int& { return session_.prefs.tuning[2].dead_spot; }, 100,
        [this] { session_.prefs.tuning[3].dead_spot = session_.prefs.tuning[2].dead_spot; });
    slider(
        0x646, [this]() -> int& { return session_.prefs.tuning[2].range; }, 100,
        [this] { session_.prefs.tuning[3].range = session_.prefs.tuning[2].range; });
    open();
}

int TuningPrefs::on_command(int id, int input) {
    if (id == -1 || id == 0x641) request_ = {Go::kOpen, 0, 0, "prefs_controls.tbi", ""};
    return input;
}

}  // namespace funk::ui
