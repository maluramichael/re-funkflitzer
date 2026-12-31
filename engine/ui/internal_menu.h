#pragma once
// The menu behind F10, the same in every rebuild (anvil re/menu.h): the settings of the launcher while the game runs,
// and for testers a teleporter into every track, on the tab Cheats. The original has
// none of this. The teleporter shows with cheats on ([display] cheats, the launcher) and never in original mode. The
// game stands still while the menu is open.
#include <functional>
#include <string>
#include <vector>

#include "core/settings.h"
#include "flow/session.h"
#include "gfx/hud.h"
#include "gfx/image.h"
#include "platform/input.h"
#include "re/menu.h"
#include "ui/menu_flow.h"

namespace funk::ui {

// What the app lends the menu.
struct InternalHost {
    std::function<Settings()> settings;          // as they are now
    std::function<void(const Settings&)> apply;  // takes them over and keeps them
};

class InternalMenu {
public:
    // `session` must outlive the menu: its keys, preferences and save folder are what the menu changes. `allowed`
    // false: it never opens.
    InternalMenu(const std::string& game_dir, Session& session, InternalHost host, bool allowed);
    InternalMenu(const InternalMenu&) = delete;
    InternalMenu& operator=(const InternalMenu&) = delete;
    InternalMenu(InternalMenu&&) = delete;
    InternalMenu& operator=(InternalMenu&&) = delete;
    ~InternalMenu() = default;

    // Takes what is meant for the menu out of `input`. true: the input was for the menu, nobody else gets it.
    bool input(WindowInput& input);
    bool is_open() const { return menu_.is_open(); }
    // The key that closed or opened the menu is still held down and does nothing in the game.
    bool swallows(int vk) const;
    // Over the picture that is about to be shown; nothing while closed. The mouse is read in its pixels.
    void draw(Image& out);
    bool has_jump() const { return !jump_.track.empty(); }
    Jump take_jump();
    // All rows, for the check against the family standard.
    const std::vector<re::menu::Entry>& entries() const { return rows_; }
    // "tab/row = value" of the selection, for the log and the tests.
    std::string selected() const;

private:
    std::vector<re::menu::Entry> build_entries();
    re::menu::Hooks hooks();
    re::menu::Canvas canvas(Image* out) const;
    re::menu::Style style(int width, int height) const;
    int menu_vk() const;
    void open();
    void key(int vk);
    void click(int x, int y);
    void changed(const std::string& id, int value);

    Session& session_;
    InternalHost host_;
    std::vector<TrackInfo> tracks_;
    std::vector<const char*> titles_;  // of the tracks, point into tracks_
    HudFonts fonts_;
    Jump jump_;
    int held_ = 0;                    // the key that opened or closed the menu, until it comes up
    int width_ = 800, height_ = 600;  // of the picture the menu was drawn over last
    std::vector<re::menu::Entry> rows_;
    re::menu::Menu menu_;  // after all it reads in its constructor
};

}  // namespace funk::ui
