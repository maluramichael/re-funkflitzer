#include "ui/options.h"

#include <algorithm>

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
    if (id == buttons_.race) {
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
