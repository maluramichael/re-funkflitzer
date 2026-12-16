// The check of the game folder of re-funkflitzer-setup.exe (setup/game_check.h) on folders made in the temp folder.
#include <filesystem>
#include <fstream>
#include <string>

#include "game_check.h"
#include "re/test.h"

using re::test::check;
namespace fs = std::filesystem;

namespace {

void put(const fs::path& file, const std::string& content) {
    fs::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary) << content;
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
