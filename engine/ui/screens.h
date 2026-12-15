#pragma once
// The menus by the name of their page file.
#include <memory>
#include <string>

#include "flow/session.h"
#include "ui/menu.h"

namespace funk::ui {

// The menu of the page `page_name` ("MainMenu.tbi"); a page without a screen of its own opens as a plain menu.
std::unique_ptr<Menu> open_menu(Resources& resources, Session& session, const std::string& page_name);

}  // namespace funk::ui
