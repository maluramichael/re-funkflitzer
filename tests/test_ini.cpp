// Ini files.
#include <fstream>
#include <iterator>

#include "data/inifile.h"
#include "re/test.h"

using re::test::check;

namespace {

funk::Blob blob_of(const std::string& text) {
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

std::string slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

}  // namespace

RE_TEST(ini_follows_the_profile_functions) {
    const std::string text =
        "; comment\r\n[Prefs]\r\nGamma = "
        "50\r\nname=\"Quoted\"\r\nNegative=-7x\r\nspeed=1.5abc\r\nGamma=99\r\n[Other]\r\n"
        "Key=on\r\n";
    funk::IniFile ini;
    std::string error;
    check(ini.parse(blob_of(text), error), "parse: " + error);
    check(ini.section_count() == 2 && ini.entry_count() == 5, "two sections, five entries");
    check(ini.get_int("prefs", "GAMMA", 1) == 50,
          "case does not matter, blanks around = are dropped, first entry wins");
    check(ini.get_string("Prefs", "name", "") == "Quoted", "quotes are dropped");
    check(ini.get_int("Prefs", "Negative", 0) == -7, "an integer stops at the first other character");
    check(ini.get_float("Prefs", "speed", 0) == 1.5f, "atof like the original");
    check(ini.get_int("Prefs", "missing", 42) == 42 && ini.get_string("Nowhere", "Key", "d") == "d", "defaults");
    check(ini.get_int("Other", "Key", 3) == 0, "text is 0 as a number");
    check(ini.has_section("OTHER") && !ini.has_section("Third"), "sections");
    check(!ini.parse(blob_of("no section here\r\n"), error), "a file without a section is rejected");
}

RE_TEST_DATA(game_ini_files) {
    funk::IniFile rcracers;
    std::string error;
    check(rcracers.parse(blob_of(slurp(game_dir + "/RCRacers.ini")), error), "RCRacers.ini: " + error);
    check(rcracers.get_int("Prefs", "Gamma", -1) == 50 && rcracers.get_string("Circuit1", "Track1", "") == "FROGPOND",
          "RCRacers.ini values");
    check(rcracers.get_int("Prefs", "computerOpponents", -1) == 3, "computerOpponents 3");
    funk::IniFile control;
    check(control.parse(blob_of(slurp(game_dir + "/control1.ini")), error), "control1.ini: " + error);
    check(
        control.get_string("Keyboard", "Accelerate", "") == "W" && control.get_string("Mouse", "active", "") == "false",
        "control1.ini values");
    funk::IniFile game;
    check(game.parse(blob_of(slurp(game_dir + "/game.ini")), error), "game.ini: " + error);
    check(game.get_string("Keyboard", "PauseGame", "") == "P", "game.ini values");
}
