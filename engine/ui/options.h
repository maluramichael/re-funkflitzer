#pragma once
// The option pages of the original (src/menus/options.cpp, raceprefs.cpp, settings.cpp, controlprefs.cpp): the
// controls (prefs_controls.tbi), the race (prefs_race.tbi), the sound (prefs_sounds.tbi) and the graphics
// (prefs_graphics.tbi). Each has tabs to the others, "save" writes the settings and goes to the main menu, "cancel"
// takes back what changed, "defaults" takes SetDefaultSettings.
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
    int on_command(int id, int input) override;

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
    void setup_displays();            // the bars, the steering and the lamp
    void select_device(int device);   // SelectDevice, 0x42aad0
    void select_player();             // SelectBindingPlayer, 0x42abb0
    void setup_game_pad_switch();     // OnSettingSwitch, 0x42ac40
    float value(DriveControl) const;  // ControlMap::GetValue of the player shown
    float level(DriveControl) const;  // the same as the bars and the steering show it
    ControlBindings& bindings() const { return session_.bindings[static_cast<std::size_t>(player_)]; }

    KeyFields fields_;
    int player_ = 0;  // g_bindingPlayer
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
