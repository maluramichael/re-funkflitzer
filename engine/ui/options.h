#pragma once
// The option pages of the original (src/menus/options.cpp, raceprefs.cpp, settings.cpp, controlprefs.cpp): the
// controls (prefs_controls.tbi), the race (prefs_race.tbi), the sound (prefs_sounds.tbi) and the graphics
// (prefs_graphics.tbi). Each has tabs to the others, "save" writes the settings and goes to the main menu, "cancel"
// takes back what changed, "defaults" takes SetDefaultSettings.
#include <functional>
#include <vector>

#include "flow/session.h"
#include "ui/key_fields.h"
#include "ui/menu.h"

namespace funk::ui {

class PrefsPage : public Menu {
public:
    // The buttons of a page: the tabs to controls, race, graphics and sound (0 for the page itself), save, cancel and
    // defaults.
    struct Buttons {
        int controls, race, graphics, sound, save, cancel, defaults;
    };
    PrefsPage(Resources& resources, Session& session, const std::string& page, const Buttons& buttons);

protected:
    // OnChoice (0x42d7d0) on `value` for the controls `ids`
    void choice(const std::vector<int>& ids, int Prefs::* value, int offset = 0);
    // OnSlider (0x42d890): a click puts the value where the pointer is, 0 to `max`
    void slider(int id, int Prefs::* value, int max);
    // the same for any setting; `changed` runs after the slider moved it
    void slider(int id, std::function<int&()> value, int max, std::function<void()> changed = {});
    int on_command(int id, int input) override;

    // The ids of the four displays of the controls the player shown holds (DrawSteering, DrawBrakeBar,
    // DrawAccelerateBar, DrawActionLamp); a page without one passes 0.
    struct Displays {
        int steering, brake, accelerate, lamp;
    };
    void show_controls(const Displays& ids);
    float value(DriveControl control) const;  // ControlMap::GetValue of the player shown
    float level(DriveControl control) const;  // the same as the displays show it

    Session& session_;
    Buttons buttons_;
};

// SetupControlPrefs (0x42a870): the device of player 1 and 2 and what it is bound to. A click on a field waits five
// seconds for a key, or a button or axis of the mouse or the joystick (BindingCapture); that is the control's and no
// other control's. Of the joysticks only the first can be chosen.
class ControlPrefs : public PrefsPage {
public:
    ControlPrefs(Resources& resources, Session& session);
    void step(const MouseState& state) override;
    void key(int vk, int ch, bool shift, bool ctrl) override;
    void key_up(int vk) override;
    void mouse_input(const WindowInput& input) override { fields_.mouse(input); }

private:
    int on_command(int id, int input) override;
    bool wants_all_keys() const override { return fields_.waits_for_key(); }
    bool wants_mouse() const override { return fields_.waits_for_mouse(); }
    bool wants_joystick() const override { return fields_.waits_for_joystick(); }
    void setup_device_buttons();
    void select_device(int device);  // SelectDevice, 0x42aad0
    void select_player();            // SelectBindingPlayer, 0x42abb0
    void setup_game_pad_switch();    // OnSettingSwitch, 0x42ac40
    ControlBindings& bindings() const { return session_.bindings[static_cast<std::size_t>(player_)]; }

    KeyFields fields_;
    int& player_;  // g_bindingPlayer
};

// SetupTuningPrefs (0x42aed0): the dead spot and the range of the three axis controls of the joystick, with the
// displays of the controls page to see what they do. "Back" goes to the controls page; the page saves nothing, the
// controls page does.
class TuningPrefs : public PrefsPage {
public:
    TuningPrefs(Resources& resources, Session& session);

private:
    int on_command(int id, int input) override;
};

class RacePrefs : public PrefsPage {
public:
    RacePrefs(Resources& resources, Session& session);  // SetupRacePrefs, 0x42d920
};

class SoundPrefs : public PrefsPage {
public:
    SoundPrefs(Resources& resources, Session& session);  // SetupSoundPrefs, 0x42dcd0
};

class GraphicsPrefs : public PrefsPage {
public:
    GraphicsPrefs(Resources& resources, Session& session);  // SetupGraphicsPrefs, 0x42df10
};

}  // namespace funk::ui
