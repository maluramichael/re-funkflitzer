// The check of the game folder of re-funkflitzer-setup.exe (setup/game_check.h) on folders made in the temp folder,
// and the built setup from the outside: a silent installation into a test root and back.
#include <windows.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>

#include "core/settings.h"
#include "game_check.h"
#include "re/test.h"

using re::test::check;
namespace fs = std::filesystem;

namespace {

void put(const fs::path& file, const std::string& content) {
    fs::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary) << content;
}

std::string slurp(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::wstring quoted(const fs::path& path) {
    return L"\"" + path.wstring() + L"\"";
}

// Its exit code, nothing if it did not start or did not end within a minute.
std::optional<int> run_setup(const std::wstring& args) {
    std::wstring command = quoted(fs::u8path(FUNK_SETUP)) + L" " + args;
    STARTUPINFOW startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, &command[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process))
        return std::nullopt;
    DWORD exit = 1;
    const bool ended = WaitForSingleObject(process.hProcess, 60000) == WAIT_OBJECT_0;
    if (ended)
        GetExitCodeProcess(process.hProcess, &exit);
    else
        TerminateProcess(process.hProcess, 1);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return ended ? std::optional<int>(static_cast<int>(exit)) : std::nullopt;
}

}  // namespace

RE_TEST(setup_checks_the_game_folder) {
    const fs::path root = fs::temp_directory_path() / "funkflitzer_test_setup";
    fs::remove_all(root);
    fs::create_directories(root);
    const auto problem = [&](const fs::path& dir) { return funk::setup::check_game_dir(dir.wstring()).problem; };

    check(!funk::setup::check_game_dir(L"").ok, "no folder chosen");
    check(!funk::setup::check_game_dir(L"Games\\Funk-Flitzer").ok && !funk::setup::check_game_dir(L"\\Games").ok,
          "a relative path is refused: it depends on where the setup was started");
    check(!funk::setup::check_game_dir(root.wstring()).ok && problem(root).find(L"RCRacers.exe") != std::wstring::npos,
          "an empty folder lacks RCRacers.exe first");

    put(root / "RCRacers.exe", "MZ");
    put(root / "RCRacers.tbv", "tbv");
    put(root / "Data" / "main.rbx", "");
    check(!funk::setup::check_game_dir(root.wstring()).ok && problem(root).find(L"main.rbx") != std::wstring::npos,
          "an empty Data\\main.rbx counts as missing");

    fs::remove(root / "Data" / "main.rbx");
    fs::create_directories(root / "Data" / "main.rbx");
    check(!funk::setup::check_game_dir(root.wstring()).ok, "a folder named main.rbx is no file");
    fs::remove(root / "Data" / "main.rbx");

    put(root / "Data" / "main.rbx", "rbx");
    check(funk::setup::check_game_dir(root.wstring()).ok, "all three files present: ok");
    check(funk::setup::check_game_dir(root.wstring() + L"\\").ok, "a trailing backslash is fine");
    fs::remove(root / "RCRacers.tbv");
    check(!funk::setup::check_game_dir(root.wstring()).ok && problem(root).find(L"RCRacers.tbv") != std::wstring::npos,
          "a missing RCRacers.tbv is named");
    fs::remove_all(root);
}

// From and into folders with umlauts, as a silent update run over a player's own settings, and away again.
RE_TEST(setup_installs_updates_and_uninstalls) {
    const fs::path base = fs::temp_directory_path() / fs::u8path("funkflitzer_test_setup_run \xc3\xbc");
    fs::remove_all(base);
    const fs::path game = base / fs::u8path("Spiel f\xc3\xbcr M\xc3\xbcller"), root = base / "root";
    put(game / "RCRacers.exe", "MZ");
    put(game / "RCRacers.tbv", "tbv");
    put(game / "Data" / "main.rbx", "rbx");
    const fs::path app = root / "app", ini = app / "funkflitzer.ini";
    const fs::path menu = root / "startmenu" / "re-funkflitzer" / "re-funkflitzer.lnk";
    const fs::path desktop = root / "desktop" / "re-funkflitzer.lnk";
    const std::wstring where = L" /testroot " + quoted(root);

    check(run_setup(L"/S /game " + quoted(base / "nothing") + where) == 3, "no game in the folder: 3");
    check(!fs::exists(app / "funkflitzer.exe"), "and nothing is installed");

    check(run_setup(L"/S /desktop /game " + quoted(game) + where) == 0, "a silent installation");
    for (const char* name :
         {"funkflitzer.exe", "re-funkflitzer-launcher.exe", "LICENSE.txt", "NOTICE.txt", "re-funkflitzer-setup.exe"})
        check(fs::exists(app / name), std::string("installed: ") + name);
    check(fs::exists(menu) && fs::exists(desktop), "both shortcuts");
    check(funk::load_launcher_game(ini.u8string()) == game.u8string(),
          "the game reads its folder back: " + funk::load_launcher_game(ini.u8string()));

    // The player's own values, a save and the logs of a run; then the next version over it.
    {
        std::ofstream(ini, std::ios::binary | std::ios::app) << "[display]\r\nvsync = 0\r\n";
    }
    put(app / "save" / "player1.dat", "save");
    put(app / "funkflitzer.log", "log");
    put(app / "funkflitzer-launcher.log", "log");
    put(app / "funkflitzer-launcher.exe", "the launcher of 0.3.0");
    check(run_setup(L"/S /force /game " + quoted(game) + where) == 0, "the update");
    check(!fs::exists(app / "funkflitzer-launcher.exe"), "the old launcher is gone, one launcher is left");
    check(slurp(ini).find("vsync = 0") != std::string::npos, "the player's settings stay");
    check(funk::load_launcher_game(ini.u8string()) == game.u8string(), "and the game folder");

    // Letters the code page of a western Windows lacks: the game reads them too.
    const fs::path other = base / fs::u8path("\xd0\x98\xd0\xb3\xd1\x80\xd1\x8b");
    fs::copy(game, other, fs::copy_options::recursive);
    check(run_setup(L"/S /game " + quoted(other) + where) == 0, "another game folder");
    check(funk::load_launcher_game(ini.u8string()) == other.u8string(),
          "the game reads it back: " + funk::load_launcher_game(ini.u8string()));

    check(run_setup(L"/S /uninstall" + where) == 0, "a silent uninstall");
    check(fs::exists(ini) && fs::exists(app / "save" / "player1.dat"), "settings and saves stay");
    for (const char* name : {"funkflitzer.exe", "re-funkflitzer-launcher.exe", "LICENSE.txt", "NOTICE.txt",
                             "re-funkflitzer-setup.exe", "funkflitzer.log", "funkflitzer-launcher.log"})
        check(!fs::exists(app / name), std::string("removed: ") + name);
    check(!fs::exists(menu) && !fs::exists(desktop), "no shortcut is left");
    fs::remove_all(base);
}
