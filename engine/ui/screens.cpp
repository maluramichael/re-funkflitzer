#include "ui/screens.h"

#include "ui/enter_name.h"
#include "ui/main_menu.h"
#include "ui/vehicle_select.h"
#include "ui/race_results.h"
#include "ui/track_select.h"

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
    if (lower(page_name) == "enter_name.tbi") return std::make_unique<EnterName>(resources, session);
    if (lower(page_name) == "name_taken.tbi") return std::make_unique<NameTaken>(resources);
    return std::make_unique<Menu>(resources, page_name);
}

}  // namespace funk::ui
