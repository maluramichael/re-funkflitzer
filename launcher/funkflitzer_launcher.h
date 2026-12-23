// What funkflitzer-launcher adds to the launcher of anvil (re::launcher): the controls of this game, its ini file, its
// game folder, the keys of both players, the copy of the CD music and its box. One control per setting of
// funkflitzer.ini, per key of control<n>.ini and per start switch of funkflitzer.exe that the menus take
// (tests/test_launcher.cpp holds this).
#pragma once
#include <optional>
#include <string>
#include <vector>

#include "re/launcher/box_view.h"

namespace funk::launcher {

re::launcher::Info info();
// Colours, icon and our own picture; with a game folder the box shows the workbench of the player's game instead.
re::launcher::ui::Theme theme();

// The box of anvil with the key names of the engine (control<n>.ini), "" for a key the game never binds.
class Box : public re::launcher::ui::BoxView {
public:
    using re::launcher::ui::BoxView::BoxView;

protected:
    std::string key_name(const re::launcher::ui::KeyInput& input) const override;
};

class Launcher : public re::launcher::Launcher {
public:
    using re::launcher::Launcher::Launcher;

    // The buggy on the workbench of the vehicle page, empty without game data.
    re::launcher::Picture title_picture() override;
    void finished(const std::string& id) override;
    // The ini of anvil, then control<n>.ini of the players whose keys changed, written by the engine.
    bool save() override;

protected:
    void declare() override;
    re::launcher::FolderState check_folder(const std::string& folder) override;
    std::optional<std::string> read_value(const re::launcher::Control& control, const re::launcher::IniFile& ini,
                                          const re::launcher::IniRef& ref) override;
    bool write_value(const re::launcher::Control& control, re::launcher::IniFile& ini,
                     const std::string& ini_id) override;
    std::vector<std::string> arguments() override;
    bool ini_allowed(size_t index) const override;
    void loaded() override;
    void changed(const std::string& id) override;
    void pressed(const std::string& id, re::launcher::Progress& progress) override;

private:
    // control<n>.ini are settings of the person: unattended runs leave them alone unless -ini names a file.
    bool own_files() const { return !background() || !switches().ini.empty(); }
    // The game folder and the save folder as the engine gets them; false: a path it cannot read.
    bool key_folders(std::string* game, std::string* save) const;

    std::string report_;  // written by the thread of the copy, read in finished()
};

}  // namespace funk::launcher
