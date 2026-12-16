#pragma once
// The option pages of the original (src/menus/options.cpp, raceprefs.cpp, settings.cpp, controlprefs.cpp): the
// controls (prefs_controls.tbi), the race (prefs_race.tbi), the sound (prefs_sounds.tbi) and the graphics
// (prefs_graphics.tbi). Each has tabs to the others, "save" writes the settings and goes to the main menu, "cancel"
// takes back what changed, "defaults" takes SetDefaultSettings.
#include <vector>

#include "flow/session.h"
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

// SetupControlPrefs (0x42a870): the keys of player 1 and 2. A click on a field waits five seconds for a key
// (BindingCapture); that key is the control's and no other control's. Only the keyboard: the mouse and the joysticks
// of the original are not part of the engine, their buttons stay on the keyboard.
class ControlPrefs : public PrefsPage {
public:
    ControlPrefs(Resources& resources, Session& session);
    void step(const MouseState& state) override;
    void key(int vk, int ch, bool shift, bool ctrl) override;

private:
    int on_command(int id, int input) override;
    std::vector<int>& keys_of(int control);
    void finish();

    const TbFont* font_ = nullptr;
    int player_ = 0;  // g_bindingPlayer
    bool wants_all_keys() const override { return capture_ != nullptr; }
    Control* capture_ = nullptr;  // BindingCapture::m_button: the field waiting for a key
    int control_ = 0;             // BindingCapture::m_control: 1 accelerate, 2 brake, 3 left, 4 right, 9 fire
    int steps_left_ = 0;          // m_timeout: five seconds
    int blink_steps_ = 0;         // m_blinkTime: a third of a second
    bool blink_ = false;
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
