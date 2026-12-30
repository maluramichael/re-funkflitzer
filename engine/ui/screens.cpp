#include "ui/screens.h"

#include "ui/cup_screens.h"
#include "ui/enter_name.h"
#include "ui/intro.h"
#include "ui/main_menu.h"
#include "ui/options.h"
#include "ui/race_keys.h"
#include "ui/race_results.h"
#include "ui/track_select.h"
#include "ui/vehicle_select.h"

namespace funk::ui {

std::unique_ptr<Menu> open_menu(Resources& resources, Session& session, const std::string& page_name) {
    if (lower(page_name) == "mainmenu.tbi") return std::make_unique<MainMenu>(resources);
    if (lower(page_name) == "track_select.tbi") return std::make_unique<TrackSelect>(resources, session);
    if (lower(page_name) == "race_results.tbi") return std::make_unique<RaceResults>(resources, session);
    const std::string name = lower(page_name);
    for (int car = 1; car <= 4; ++car) {
        if (name == lower(garage_page(car))) return std::make_unique<Garage>(resources, session);
        if (name == lower(paint_page(car))) return std::make_unique<PaintShop>(resources, session);
    }
    if (name == "about_veh.tbi") return std::make_unique<AboutCars>(resources);
    if (name == "race_setup.tbi") return std::make_unique<RaceKeys>(resources, session);
    if (name == "exit_rc.tbi") return std::make_unique<ExitDialog>(resources);
    if (name == "sierra.tbi") return std::make_unique<IntroLogo>(resources, session, page_name, "tp_anm.tbi");
    if (name == "tp_anm.tbi") return std::make_unique<IntroLogo>(resources, session, page_name, "Intro.avi");
    if (lower(page_name) == "enter_name.tbi") return std::make_unique<EnterName>(resources, session);
    if (lower(page_name) == "name_taken.tbi") return std::make_unique<NameTaken>(resources);
    if (name == "prefs_controls.tbi") return std::make_unique<ControlPrefs>(resources, session);
    if (name == "prefs_tuning.tbi") return std::make_unique<TuningPrefs>(resources, session);
    if (name == "prefs_race.tbi") return std::make_unique<RacePrefs>(resources, session);
    if (name == "prefs_sounds.tbi") return std::make_unique<SoundPrefs>(resources, session);
    if (name == "prefs_graphics.tbi") return std::make_unique<GraphicsPrefs>(resources, session);
    if (name == "circ_signin.tbi") return std::make_unique<CupSignIn>(resources, session);
    if (name == "delete_player.tbi") return std::make_unique<DeletePlayer>(resources, session);
    if (name == "cont_circuit.tbi") return std::make_unique<ContinueCup>(resources, session);
    if (name == "circuit_sel.tbi") return std::make_unique<CupSelect>(resources, session);
    if (name == "upgrade.tbi") return std::make_unique<UpgradeShop>(resources, session);
    if (name == "nextrace.tbi") return std::make_unique<CupRanking>(resources, session);
    if (name == "heat_results.tbi") return std::make_unique<HeatResults>(resources, session);
    if (name == "circuit_results.tbi") return std::make_unique<CupReward>(resources, session);
    return std::make_unique<Menu>(resources, page_name);
}

}  // namespace funk::ui
