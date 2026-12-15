#include "ui/menu.h"

namespace funk::ui {

Menu::Menu(Resources& resources, const std::string& page_name) {
    page_ = std::make_unique<Page>(resources, page_name);
    if (!page_->ok()) {
        error_ = page_name + ": " + page_->error();
        return;
    }
    const std::string pal = page_name.substr(0, page_name.find_last_of('.')) + ".pal";
    palette_ = resources.palette(pal);
    if (palette_ == nullptr) {
        error_ = pal + ": " + resources.error();
        return;
    }
    ok_ = true;
}

void Menu::open() {
    page_->on_command = [this](int id, int input) { return on_command(id, input); };
}

}  // namespace funk::ui
