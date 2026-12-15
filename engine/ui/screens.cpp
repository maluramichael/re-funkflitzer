#include "ui/screens.h"

#include "ui/main_menu.h"

namespace funk::ui {

std::unique_ptr<Menu> open_menu(Resources& resources, const std::string& page_name) {
    if (lower(page_name) == "mainmenu.tbi") return std::make_unique<MainMenu>(resources);
    return std::make_unique<Menu>(resources, page_name);
}

}  // namespace funk::ui
