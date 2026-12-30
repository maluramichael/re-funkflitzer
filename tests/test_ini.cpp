// Ini files.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "core/settings.h"
#include "data/inifile.h"
#include "funkflitzer_launcher.h"
#include "re/launcher/system.h"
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
    check(ini.section_count() == 2 && ini.entry_count() == 6, "two sections, six entries");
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

RE_TEST(ini_save_settings_changes_only_the_value) {
    // every key the engine writes, so that nothing has to be added, plus what it does not know
    const std::string before =
        "; my comment\r\n[display]\r\nwindow=borderless\r\nwidth = 1280\r\nheight = 720\r\nrenderer = gdi\r\n"
        "vsync = 0\r\nzoom = 1.5\r\nborders = black\r\nperformance_display = off\r\n"
        "performance_corner = top_left\r\nskip_intro = 0\r\noriginal = 0\r\nmenu_key = F9\r\ncheats = 1\r\n"
        "\r\n[mods]\r\nlist = a\r\n[sound]\r\nmaster_volume = 80\r\nsfx_volume = 40\r\nengine_volume = 50\r\n"
        "voice_volume = 60\r\nmusic_volume = 70\r\n";
    const std::string path = (std::filesystem::temp_directory_path() / "funkflitzer_test_save.ini").string();
    std::ofstream(path, std::ios::binary) << before;
    funk::Settings s = funk::load_settings(path);
    check(s.display.width == 1280 && s.sound.music == 70 && s.cheats, "read");
    s.display.width = 1600;
    check(funk::save_settings(path, s), "save");
    std::string expected = before;
    expected.replace(expected.find("width = 1280"), 12, "width = 1600");
    check(slurp(path) == expected, "only the value changed: " + slurp(path));
    std::remove(path.c_str());
}

// funkflitzer.ini as release 0.3.0 wrote it: engine and launcher read the old names, a save writes the new ones.
RE_TEST(ini_old_names_of_release_0_3_0) {
    const std::string before =
        "[display]\r\nskip_intro = 0\r\ncheats = 1\r\n[sound]\r\nsound_volume = 35\r\nengine_volume = 50\r\n"
        "announcer_volume = 60\r\nmusic_volume = 45\r\n";
    const std::string path = (std::filesystem::temp_directory_path() / "funkflitzer_test_old.ini").string();
    std::ofstream(path, std::ios::binary) << before;
    const funk::Settings engine = funk::load_settings(path);
    check(engine.sound.sound == 35 && engine.sound.announcer == 60 && engine.sound.master == 100, "the engine");

    funk::launcher::Box view{funk::launcher::theme()};
    funk::launcher::Launcher launcher{funk::launcher::info(), view};
    view.attach(launcher);
    launcher.start(re::launcher::executable_dir(), {"-background", "-ini", path});
    const auto value = [&](const char* id) { return launcher.model.value(id); };
    check(value("sfx_volume") == "35" && value("voice_volume") == "60" && value("music_volume") == "45" &&
              value("master_volume") == "100" && value("cheats") == "1" && value("skip_intro") == "0",
          "the launcher: " + value("sfx_volume") + " " + value("voice_volume"));

    const auto renamed = [&](const char* who) {
        const std::string text = slurp(path);
        check(text.find("sfx_volume = 35") != std::string::npos &&
                  text.find("voice_volume = 60") != std::string::npos &&
                  text.find("sound_volume") == std::string::npos && text.find("announcer_volume") == std::string::npos,
              std::string(who) + " writes the new names: " + text);
    };
    check(launcher.save(), "the launcher saves");
    renamed("the launcher");
    std::ofstream(path, std::ios::binary) << before;
    check(funk::save_settings(path, engine), "the engine saves");
    renamed("the engine");
    std::remove(path.c_str());
}

// The switches in every word the shared check boxes read.
RE_TEST(ini_switches_take_every_word) {
    for (const char* word : {"1", "yes", "ON", "True"}) {
        const funk::Settings s = funk::parse_settings(std::string("[display]\ncheats = ") + word + "\n");
        check(s.cheats, word);
    }
    for (const char* word : {"0", "no", "Off", "false"}) {
        const funk::Settings s = funk::parse_settings(std::string("[display]\nvsync = ") + word + "\n");
        check(!s.display.vsync, word);
    }
    check(funk::parse_settings("[display]\nvsync = maybe\n").display.vsync, "an unknown word keeps the default");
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
