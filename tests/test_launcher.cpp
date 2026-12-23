// The launcher: a control for every setting and switch, funkflitzer.ini as the engine reads it (also the ones of the
// launcher before), the keys of control<n>.ini both ways, and the game started with what was chosen.
#include <windows.h>

#include <chrono>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/settings.h"
#include "data/controls.h"
#include "funkflitzer_launcher.h"
#include "re/launcher/system.h"
#include "re/test.h"

using re::test::check;
using namespace re::launcher;
namespace ui = re::launcher::ui;

namespace {

std::string content(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// What the first group of `pattern` matches in a file.
std::set<std::string> matches(const char* path, const char* pattern) {
    const std::string text = content(path);
    const std::regex expression(pattern);
    std::set<std::string> out;
    for (std::sregex_iterator at(text.begin(), text.end(), expression), end; at != end; ++at) out.insert((*at)[1]);
    return out;
}

std::string listed(const std::vector<std::string>& names) {
    std::string out;
    for (const std::string& name : names) out += " " + name;
    return out;
}

// A folder of its own below the test program, empty.
std::string fresh_folder(const char* what) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::string dir = join_path(join_path(executable_dir(), "launcher-test"), what + std::to_string(stamp));
    check(make_dirs(dir), dir);
    return dir;
}

// The launcher without a window. The game folder holds what the launcher looks for and nothing that can be read.
struct Rig {
    funk::launcher::Box view{funk::launcher::theme()};
    funk::launcher::Launcher launcher{funk::launcher::info(), view};
    std::string dir = fresh_folder("rig"), game = join_path(dir, "game"), ini = join_path(dir, "funkflitzer.ini");

    explicit Rig(const std::string& stored = {}, std::vector<std::string> args = {}) {
        check(write_file(join_path(game, "Data/main.rbx"), "x"), "main.rbx");
        if (!stored.empty()) check(write_file(ini, stored), "write the ini");
        args.insert(args.begin(), {"-background", "-ini", ini});
        view.attach(launcher);
        launcher.start(dir, args);
    }
    std::string value(const char* id) const { return launcher.model.value(id); }
    std::string disabled(const char* id) const { return launcher.model.disabled_reason(*launcher.model.find(id)); }
};

// Switches of app/main.cpp without a control, each with the reason.
const std::vector<std::pair<std::string, const char*>> kNoControl = {
    {"-menu", "passed always"},
    {"-showcase-record", "the earlier name of -record"},
    {"-import-music", "the button on the Sound page copies the music itself"},
    {"-renderer", "in funkflitzer.ini"},
    {"-mode", "in funkflitzer.ini"},
    {"-size", "in funkflitzer.ini"},
    {"-zoom", "in funkflitzer.ini"},
    {"-borders", "in funkflitzer.ini"},
    {"-sound-volume", "in funkflitzer.ini"},
    {"-engine-volume", "in funkflitzer.ini"},
    {"-announcer-volume", "in funkflitzer.ini"},
    {"-music-volume", "in funkflitzer.ini"},
    {"-skipintro", "in funkflitzer.ini"},
    {"-original", "in funkflitzer.ini"},
    {"-race", "other mode"},
    {"-track", "other mode"},
    {"-scene", "other mode"},
    {"-oracle", "other mode"},
    {"-view", "other mode"},
    {"-menushot", "other mode"},
    {"-out", "other mode"},
    {"-simdump", "other mode"},
    {"-frames", "other mode"},
    {"-resync", "other mode"},
    {"-fncheck", "other mode"},
    {"-fn", "other mode"},
    {"-inject", "other mode"},
    {"-nocollect", "other mode"},
    {"-aionly", "other mode"},
    {"-human", "other mode"},
    {"-count", "other mode"},
    {"-free", "other mode"},
    {"-from", "other mode"},
    {"-steps", "other mode"},
    {"-every", "other mode"},
    {"-tol", "other mode"},
    {"-seconds", "test switch: ends a hidden run of the menus"},
};

// The settings and [launcher] as the launcher before this one left them: spaces around "=", a comment, a key of the
// player's own, "fullscreen" as the window mode, an umlaut in the ANSI code page, CRLF.
const char* const kOldIni =
    "; mine\r\n[display]\r\nwindow = fullscreen\r\nwidth = 1600\r\nheight = 900\r\nrenderer = gdi\r\nvsync = 0\r\n"
    "zoom = 1.5\r\nborders = black\r\nskip_intro = 0\r\noriginal = 0\r\nmine = 7\r\n[sound]\r\nsound_volume = 33\r\n"
    "engine_volume = 100\r\nannouncer_volume = 100\r\nmusic_volume = 70\r\n[launcher]\r\ngame=\r\n"
    "save=E:\\Sp\xE4le\r\nlaps=3\r\ncup=1\r\nrecord_music=0\r\nseed=0xdc046e\r\n";

}  // namespace

RE_TEST(launcher_every_switch_has_a_control) {
    const std::set<std::string> read = matches(FUNK_MAIN_CPP, "== L\"(-[a-z-]+)\"");
    check(read.size() > 30, "the parser of the game was read: " + std::to_string(read.size()));
    std::set<std::string> excused;
    for (const auto& entry : kNoControl) excused.insert(entry.first);
    std::vector<std::string> wanted;
    for (const std::string& name : read)
        if (!excused.count(name)) wanted.push_back(name);
    Rig rig;
    const std::vector<std::string> missing = rig.launcher.model.uncovered_switches(wanted);
    check(missing.empty(), "no control for" + listed(missing));
    for (const Control& control : rig.launcher.model.controls()) {
        if (!control.has_arg) continue;
        const std::string name = control.arg.form == Form::Flag ? control.arg.on.at(0) : control.arg.name;
        check(read.count(name) == 1, "the game does not know " + name);
    }
}

RE_TEST(launcher_every_setting_has_a_control) {
    const std::set<std::string> read = matches(FUNK_SETTINGS_CPP, "key == \"([a-z_]+)\"");
    std::set<std::string> written;
    std::vector<std::pair<std::string, std::string>> keys;
    for (const funk::SettingLine& line : funk::setting_lines(funk::Settings{})) {
        written.insert(line.key);
        keys.emplace_back(line.section, line.key);
    }
    check(read == written && read.size() == 13, "the keys the engine reads are the ones it writes");
    Rig rig;
    const std::vector<std::string> missing = rig.launcher.model.uncovered_keys("game", keys);
    check(missing.empty(), "no control for" + listed(missing));
    check(ui::theme_problems(funk::launcher::theme()).empty(), "the colours can be read");
    check(!funk::launcher::theme().title.empty() && !funk::launcher::theme().lettering.empty() &&
              !funk::launcher::theme().icon.empty(),
          "the built-in pictures are inside");
}

RE_TEST(launcher_keeps_ini_files_of_players) {
    Rig rig(kOldIni);
    check(rig.value("window") == "borderless" && rig.value("window_size") == "1600x900" &&
              rig.value("renderer") == "gdi" && rig.value("vsync") == "0" && rig.value("zoom") == "1.5" &&
              rig.value("borders") == "black" && rig.value("skip_intro") == "0" && rig.value("sound_volume") == "33",
          "settings: " + rig.value("window") + " " + rig.value("window_size") + " " + rig.value("zoom"));
    check(rig.value("save_dir") == "E:\\Sp\xC3\xA4le" && rig.value("laps") == "3" && rig.value("cup") == "1" &&
              rig.value("seed") == "0xdc046e",
          "[launcher]: " + rig.value("save_dir") + " " + rig.value("laps"));
    check(rig.launcher.save() && content(rig.ini) == kOldIni, "nothing changed, nothing written: " + content(rig.ini));
    rig.launcher.set("zoom", "2");
    rig.launcher.set("music_volume", "40");
    check(rig.launcher.save(), "save");
    std::string expected = kOldIni;
    expected.replace(expected.find("zoom = 1.5"), 10, "zoom = 2");
    expected.replace(expected.find("music_volume = 70"), 17, "music_volume = 40");
    check(content(rig.ini) == expected, "only the changed lines: " + content(rig.ini));
    const funk::Settings engine = funk::load_settings(rig.ini);
    check(engine.display.zoom == 2.0f && engine.sound.music == 40 && engine.display.width == 1600 &&
              engine.display.mode == funk::WindowMode::Borderless,
          "the engine reads what the launcher wrote");
}

RE_TEST(launcher_reads_what_the_engine_would_read) {
    Rig rig("[display]\r\nwidth = 100\r\nrenderer = vulkan\r\nzoom = 99\r\n[launcher]\r\nlaps=x3\r\nseed=nothex\r\n");
    check(rig.value("window_size") == "1920x1080" && rig.value("renderer") == "auto" && rig.value("zoom") == "1" &&
              rig.value("laps").empty() && rig.value("seed").empty(),
          "defaults for what nobody would take: " + rig.value("window_size") + " " + rig.value("renderer"));
}

RE_TEST(launcher_command_line_and_greyed_controls) {
    Rig rig;
    check(rig.launcher.command_preview().find("-menu") != std::string::npos, rig.launcher.command_preview());
    check(rig.disabled("skip_intro").empty() && rig.disabled("window_size").empty(), "all free at first");
    check(!rig.disabled("laps").empty() && !rig.disabled("cup").empty() && !rig.disabled("record_music").empty() &&
              !rig.disabled("quit").empty() && !rig.disabled("background").empty(),
          "video and screenshot things need a file");
    rig.launcher.set("original", "1");
    rig.launcher.set("window", "borderless");
    check(!rig.disabled("skip_intro").empty() && !rig.disabled("window_size").empty(),
          "greyed in original mode and borderless");
    rig.launcher.set("shot", "menu.bmp");
    check(rig.disabled("quit").empty() && !rig.disabled("background").empty(), "a hidden game would never end");
    rig.launcher.set("quit", "1");
    check(rig.disabled("background").empty(), "it ends after the picture");

    for (const auto& [id, value] : std::vector<std::pair<const char*, const char*>>{{"game_dir", "E:\\my games"},
                                                                                    {"save_dir", "E:\\saves"},
                                                                                    {"autopilot", "1"},
                                                                                    {"record", "race.mp4"},
                                                                                    {"laps", "3"},
                                                                                    {"cup", "1"},
                                                                                    {"record_music", "1"},
                                                                                    {"seed", "0xdc046e"},
                                                                                    {"background", "1"}})
        rig.launcher.set(id, value);
    const std::string line = rig.launcher.command_preview();
    for (const char* part :
         {"-menu", "-game \"E:\\my games\"", "-save E:\\saves", "-autopilot", "-record race.mp4", "-laps 3", "-cup",
          "-record-music", "-seed 0xdc046e", "-shot menu.bmp", "-quit", "-background"})
        check(line.find(part) != std::string::npos, std::string(part) + " in " + line);
    rig.launcher.set("record", "");
    const std::string without = rig.launcher.command_preview();
    check(without.find("-laps") == std::string::npos && without.find("-cup") == std::string::npos,
          "laps and cup only with a video: " + without);
}

RE_TEST(launcher_refuses_what_the_game_would_misread) {
    const std::string before = "[display]\r\nzoom = 1\r\n";
    Rig rig(before);
    for (const auto& [id, value] : std::vector<std::pair<const char*, const char*>>{{"zoom", "9"},
                                                                                    {"zoom", "1,5"},
                                                                                    {"window_size", "100x100"},
                                                                                    {"window_size", "400x300"},
                                                                                    {"seed", "123456789"}}) {
        rig.launcher.model.reset("*");
        rig.launcher.set(id, value);
        check(!rig.launcher.problems(false).empty(), std::string(id) + " = " + value);
    }
    rig.launcher.set("record", "race.mp4");
    for (const char* laps : {"1000", "-1", "2.5", "x"}) {
        rig.launcher.set("laps", laps);
        check(!rig.launcher.problems(false).empty(), std::string("laps = ") + laps);
    }
    rig.launcher.model.reset("*");
    rig.launcher.set("zoom", "9");
    check(!rig.launcher.save() && content(rig.ini) == before, "Save writes nothing while a value is wrong");

    Rig nothing;
    nothing.launcher.set("game_dir", nothing.dir);  // no Data\main.rbx there
    check(!nothing.launcher.folder_state().ok &&
              nothing.launcher.folder_state().text.find("Data\\main.rbx") != std::string::npos,
          nothing.launcher.folder_state().text);
    check(!nothing.disabled("music_cd").empty(), "no copy without game data");
    check(nothing.launcher.title_picture().empty(), "the built-in screenshot without game data");
    nothing.launcher.set("game_dir", "");  // the folder of the launcher, which holds no game either
    check(!nothing.launcher.folder_state().ok, "an empty field is the folder of the launcher");
}

RE_TEST(launcher_copies_the_music_of_a_cd_image) {
    Rig rig;
    const std::string bin = std::string(2 * 2352, 'A');
    check(write_file(join_path(rig.dir, "disc.bin"), bin), "bin");
    check(write_file(join_path(rig.dir, "disc.cue"),
                     "FILE \"disc.bin\" BINARY\r\n  TRACK 01 AUDIO\r\n    INDEX 01 00:00:00\r\n"),
          "cue");
    rig.launcher.set("game_dir", rig.game);
    rig.launcher.set("music_cue", join_path(rig.dir, "disc.cue"));
    Progress quiet;
    rig.launcher.press("music_cd", quiet);
    rig.launcher.finished("music_cd");
    check(rig.value("music_report") == "Music copied: 1 new, 0 already there.", rig.value("music_report"));
    check(file_size(join_path(rig.game, "music/track01.wav")) == 44 + bin.size(), "the track is there");
    rig.launcher.set("music_cue", join_path(rig.dir, "none.cue"));
    rig.launcher.press("music_cd", quiet);
    rig.launcher.finished("music_cd");
    check(rig.value("music_report").find("not copied") != std::string::npos, rig.value("music_report"));
}

namespace {

// control<n>.ini as the game ships it: more controls than the engine drives, a chord among them.
std::string shipped(const char* accelerate, const char* fire) {
    return std::string("[Keyboard]\r\nactive=true\r\nAccelerate=") + accelerate +
           "\r\nBrake=S\r\nTurnLeft=A\r\nTurnRight=D\r\nFire=" + fire +
           "\r\nTrick2=Control 1\r\n[Mouse]\r\nactive=false\r\n";
}

// Presses a key cap of the Controls page and then the key with this Windows code.
void bind(Rig& rig, const char* control, int code) {
    ui::KeyInput enter, key;
    enter.key = ui::Key::Enter;
    key.code = code;
    check(rig.view.focus(std::string("c:") + control + "#0"), std::string("no key cap of ") + control);
    rig.view.key(enter);
    rig.view.key(key);
}

}  // namespace

RE_TEST(launcher_every_key_of_the_players_has_a_control) {
    // What the engine reads of [Keyboard]. "active" of the device sections has no control: the engine drives by the
    // keyboard only and writes it as the active one, mouse and joystick bindings of the original are not read.
    std::vector<std::pair<std::string, std::string>> keys;
    for (const std::string& key : matches(FUNK_CONTROLS_CPP, "get_string\\(\"Keyboard\", \"([A-Za-z]+)\""))
        if (key != "active") keys.emplace_back("Keyboard", key);
    check(keys.size() == 5, "the reader of the engine was read: " + std::to_string(keys.size()));
    Rig rig;
    for (const char* ini : {"control1", "control2"}) {
        const std::vector<std::string> missing = rig.launcher.model.uncovered_keys(ini, keys);
        check(missing.empty(), std::string(ini) + ": no control for" + listed(missing));
    }
}

RE_TEST(launcher_and_game_share_the_keys) {
    Rig rig;
    const std::string first = shipped("W", "Space"), second = shipped("Up", "Enter");
    check(write_file(join_path(rig.game, "control1.ini"), first), "control1.ini");
    check(write_file(join_path(rig.game, "control2.ini"), second), "control2.ini");
    rig.launcher.set("game_dir", rig.game);
    check(rig.value("p1_accelerate") == "W" && rig.value("p1_fire") == "Space" && rig.value("p2_accelerate") == "Up" &&
              rig.value("p2_left") == "A",
          "the game's own keys: " + rig.value("p1_accelerate") + " " + rig.value("p2_accelerate"));

    // Keys pressed on the page, spelled as the engine spells them. Escape and F1 are never bound.
    rig.launcher.view().show("controls", "");
    bind(rig, "p1_fire", VK_PRIOR);
    bind(rig, "p1_brake", VK_CONTROL);
    bind(rig, "p1_left", VK_F1);
    check(rig.value("p1_fire") == "PgUp" && rig.value("p1_brake") == "Control" && rig.value("p1_left") == "A",
          "bound: " + rig.value("p1_fire") + " " + rig.value("p1_brake") + " " + rig.value("p1_left"));
    bind(rig, "p1_right", VK_OEM_COMMA);
    check(rig.value("p1_right") == ",", "a comma is a key: " + rig.value("p1_right"));

    const std::string save = join_path(rig.dir, "save");
    check(rig.launcher.save(), "save");
    funk::KeyBindings one = funk::load_player_keys(rig.game, save, 1);
    check(one.accelerate == std::vector<int>{'W'} && one.fire == std::vector<int>{VK_PRIOR} &&
              one.brake == std::vector<int>{VK_CONTROL} && one.turn_right == std::vector<int>{VK_OEM_COMMA},
          "the engine reads what the launcher wrote");
    check(!file_exists(join_path(save, "control2.ini")), "player 2 changed nothing");
    check(content(join_path(rig.game, "control1.ini")) == first, "the game's own file stays");

    // A key of one player leaves the other one, as in the game.
    rig.launcher.set("p2_fire", "W");
    check(rig.value("p1_accelerate").empty() && rig.value("p2_fire") == "W", "W left player 1");
    check(rig.launcher.save(), "save both");
    check(funk::load_player_keys(rig.game, save, 1).accelerate.empty() &&
              funk::load_player_keys(rig.game, save, 2).fire == std::vector<int>{'W'},
          "both files");

    // What the controls page of the game saved shows up, also a chord. Another save folder has other keys.
    funk::KeyBindings game_keys;
    game_keys.accelerate = {VK_CONTROL, '1'};
    check(funk::save_player_keys(save, 1, game_keys), "the game saves");
    rig.launcher.reload();
    check(rig.value("p1_accelerate") == "Control 1" && rig.value("p1_fire").empty(),
          "the keys of the game: " + rig.value("p1_accelerate"));
    rig.launcher.set("save_dir", join_path(rig.dir, "other"));
    check(rig.value("p1_accelerate") == "W" && rig.value("p1_fire") == "Space", "no keys saved there");
    rig.launcher.reset_defaults("controls");
    check(rig.value("p1_accelerate") == "W" && rig.value("p2_accelerate") == "Up", "defaults are the game's keys");

    rig.launcher.set("p1_fire", "Warp");
    check(!rig.launcher.problems(false).empty() && !rig.launcher.save(), "no key is called Warp");
}

// The files of a real installation, read by the launcher and by the engine.
RE_TEST_DATA(launcher_shows_the_keys_of_the_installed_game) {
    Rig rig;
    rig.launcher.set("game_dir", game_dir);
    const funk::KeyBindings keys = funk::load_player_keys(game_dir, join_path(rig.dir, "save"), 1);
    check(!keys.accelerate.empty() && rig.value("p1_accelerate") == funk::binding_text(keys.accelerate) &&
              rig.value("p1_fire") == funk::binding_text(keys.fire),
          "player 1: " + rig.value("p1_accelerate") + " " + rig.value("p1_fire"));
}

namespace {

// Starts the launcher copied to `folder` and waits for it; its exit code.
DWORD run_launcher(const std::string& folder, const std::string& arguments) {
    std::string command = "\"" + join_path(folder, "funkflitzer-launcher.exe") + "\" " + arguments;
    STARTUPINFOA start = {};
    start.cb = sizeof(start);
    PROCESS_INFORMATION process = {};
    if (!CreateProcessA(nullptr, &command[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &process))
        return static_cast<DWORD>(-1);
    if (WaitForSingleObject(process.hProcess, 120000) != WAIT_OBJECT_0) TerminateProcess(process.hProcess, 2);
    DWORD code = static_cast<DWORD>(-1);
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return code;
}

// Launcher and game in a folder of their own, without settings: the ones next to the build stay as they are.
std::string fresh_install() {
    const std::string folder = fresh_folder("install");
    for (const char* source : {FUNK_PROGRAM, FUNK_LAUNCHER})
        check(CopyFileA(source, join_path(folder, file_name(source)).c_str(), FALSE) != FALSE, source);
    return folder;
}

std::string quoted(const std::string& text) {
    return "\"" + text + "\"";
}

}  // namespace

RE_TEST(launcher_window_takes_its_picture) {
    const std::string folder = fresh_install();
    const std::string picture = join_path(folder, "window.png");
    for (const char* page : {"game", "picture", "sound", "controls", "workshop"}) {
        DeleteFileA(picture.c_str());
        const DWORD code = run_launcher(folder, std::string("-tab ") + page + " -shot " + quoted(picture));
        check(code == 0 && content(picture).compare(1, 3, "PNG") == 0, std::string(page) + ": " + std::to_string(code));
    }
    check(run_launcher(folder, "-set nothing=1 -quit") == 2, "an unknown control is an error");
}

// The game starts with the folder and the switches chosen in the launcher, the settings go to its ini file.
RE_TEST_DATA(launcher_starts_the_game_as_chosen) {
    const std::string folder = fresh_install();
    const std::string ini = join_path(folder, "funkflitzer.ini"), shot = join_path(folder, "menu.bmp");
    const DWORD code = run_launcher(folder, "-ini " + quoted(ini) + " -game " + quoted(game_dir) +
                                                " -set zoom=2 -set renderer=gdi -set " + quoted("shot=" + shot) +
                                                " -set quit=1 -play -background");
    check(code == 0, "exit code " + std::to_string(code));
    check(content(shot).size() > 100000, "the picture of the menu");
    const funk::Settings stored = funk::load_settings(ini);
    check(stored.display.zoom == 2.0f && stored.display.renderer == "gdi", "the chosen settings are stored");
    check(content(ini).find("game = ") != std::string::npos || content(ini).find("game=") != std::string::npos,
          "the game folder is remembered: " + content(ini));

    Rig rig;
    rig.launcher.set("game_dir", game_dir);
    const Picture title = rig.launcher.title_picture();
    check(title.width == 460 && title.height == 520, "the box shows the player's workbench");
}
