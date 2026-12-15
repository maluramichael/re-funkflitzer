#include "ui/shot.h"

#include <cstdio>
#include <fstream>

#include "ui/screens.h"

namespace funk::ui {

std::string render_menu(Resources& resources, const std::string& what, Canvas& canvas, Palette& palette,
                        std::string* listing) {
    const std::string screen = what.substr(0, what.find(':'));
    Session session(resources.game_dir(), "");
    std::unique_ptr<Menu> menu = open_menu(resources, session, screen);
    if (!menu->ok()) return menu->error();
    MouseState nowhere;
    nowhere.valid = false;
    menu->step(nowhere);  // the first step runs the handlers that hide or show controls
    for (std::size_t at = what.find(':'); at != std::string::npos; at = what.find(',', at + 1)) {
        int id = 0, n = 0;
        if (std::sscanf(what.c_str() + at + 1, "steps=%d", &n) == 1) {
            for (int i = 0; i < n; ++i) menu->step(nowhere);
        } else if (std::sscanf(what.c_str() + at + 1, "%d=%d", &id, &n) == 2) {
            menu->page().set_frame(id, n);
        }
    }
    Page& page = menu->page();
    canvas = Canvas(page.width(), page.height());
    page.draw(canvas);
    palette = menu->palette();
    if (listing != nullptr) {
        // the controls, for looking at a page without the original
        for (const auto& c : page.controls()) {
            *listing += "id " + std::to_string(c->id) + " type " + std::to_string(c->type) + " flags " +
                        std::to_string(c->flags) + " rect " + std::to_string(c->x) + "," + std::to_string(c->y) + " " +
                        std::to_string(c->width) + "x" + std::to_string(c->height) + " frames " +
                        std::to_string(c->first_frame) + "+" + std::to_string(c->frame_count) + " frame " +
                        std::to_string(c->frame) + " state " + std::to_string(c->state) + "\n";
        }
    }
    return {};
}

std::string menu_shot(const std::string& game_dir, const std::string& what, const std::string& out) {
    Resources resources;
    std::string error;
    if (!resources.open(game_dir, error)) return error;
    Canvas canvas(1, 1);
    Palette palette{};
    std::string listing;
    error = render_menu(resources, what, canvas, palette, &listing);
    if (!error.empty()) return error;
    if (!save_bmp(canvas.to_image(palette), out)) return "cannot write " + out;
    // the raw indices, which tools/menucmp.py compares with the original's buffer
    std::ofstream idx(out + ".idx", std::ios::binary);
    idx.write(reinterpret_cast<const char*>(canvas.pixels.data()), static_cast<std::streamsize>(canvas.pixels.size()));
    std::ofstream(out + ".txt") << listing;
    return {};
}

}  // namespace funk::ui
