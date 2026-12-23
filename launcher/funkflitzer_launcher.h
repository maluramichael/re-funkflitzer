// What funkflitzer-launcher adds to the launcher of anvil (re::launcher): the controls of this game, its ini file, its
// game folder, the copy of the CD music and its box. One control per setting of funkflitzer.ini and per start switch
// of funkflitzer.exe that the menus take (tests/test_launcher.cpp holds this).
#pragma once
#include <optional>
#include <string>
#include <vector>

#include "re/launcher/box_view.h"

namespace funk::launcher {

re::launcher::Info info();
// Colours, icon and our own picture; with a game folder the box shows the workbench of the player's game instead.
re::launcher::ui::Theme theme();

class Launcher : public re::launcher::Launcher {
public:
    using re::launcher::Launcher::Launcher;

    // The buggy on the workbench of the vehicle page, empty without game data.
    re::launcher::Picture title_picture() override;
    void finished(const std::string& id) override;

protected:
    void declare() override;
    re::launcher::FolderState check_folder(const std::string& folder) override;
    std::optional<std::string> read_value(const re::launcher::Control& control, const re::launcher::IniFile& ini,
                                          const re::launcher::IniRef& ref) override;
    bool write_value(const re::launcher::Control& control, re::launcher::IniFile& ini,
                     const std::string& ini_id) override;
    std::vector<std::string> arguments() override;
    void pressed(const std::string& id, re::launcher::Progress& progress) override;

private:
    std::string report_;  // written by the thread of the copy, read in finished()
};

}  // namespace funk::launcher
