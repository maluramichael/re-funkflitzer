#pragma once
// The option pages of the original (src/menus/options.cpp, raceprefs.cpp, settings.cpp): the race (prefs_race.tbi),
// the sound (prefs_sounds.tbi) and the graphics (prefs_graphics.tbi). Each has tabs to the others, "save" writes the
// settings and goes to the main menu, "cancel" reads them again, "defaults" takes SetDefaultSettings. The page of the
// controls (prefs_controls.tbi) is not ported: its tab does nothing yet.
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
