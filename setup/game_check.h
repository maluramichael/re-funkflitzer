#pragma once
// The check of the game folder for re-funkflitzer-setup.exe (docs/installer.md). Windows API only, so that setup and
// funkflitzer_test run the same code (tests/test_setup.cpp).
#include <string>

namespace funk::setup {

struct GameCheck {
    bool ok = false;
    std::wstring problem;  // when not ok: what is wrong, as text for the player
};

// The folder must be a full path ("C:\..." or "\\server\...": a relative one would depend on the folder the setup was
// started in) and hold RCRacers.exe, RCRacers.tbv and Data\main.rbx, none of them empty. Only presence counts: the
// engine reads data and does not care which version of the exe lies next to it.
GameCheck check_game_dir(const std::wstring& dir);

}  // namespace funk::setup
