// One test per kind of report that players wrote on GitHub for one of our game rebuilds. The kind counts for every
// game: a fault that was found in one is looked for in all. The names start with report_, the family check looks for
// them.
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "audio/sound_system.h"
#include "core/elapsed.h"
#include "core/folders.h"
#include "core/settings.h"
#include "data/avi.h"
#include "flow/players.h"
#include "gfx/letterbox.h"
#include "gfx/view.h"
#include "re/log.h"
#include "re/test.h"
#include "re/user_dir.h"
#include "small_files.h"
#include "ui/menu_screen.h"
#include "world/track.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/wait.h>
#endif

using re::test::check;
using namespace funk::test;
namespace fs = std::filesystem;

namespace {

constexpr bool kWithIntro = true;  // the logos and the film come first, as in the original
constexpr bool kNoIntro = false;
// a folder name with spaces, German umlauts and Cyrillic letters, in UTF-8
const char* const kOddName = "Spiele Ümlaut Кириллица";

std::string slurp(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void write_file(const fs::path& path, const Bytes& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

// A game folder of the test: an empty one that the test removes at its end.
struct TempFolder {
    fs::path path;
    // the name is UTF-8; a plain path would take it in the code page of the process
    explicit TempFolder(const std::string& name)
        : path(fs::temp_directory_path() / fs::u8path("funkflitzer_report_" + name)) {
        std::error_code ignored;
        fs::remove_all(path, ignored);
        fs::create_directories(path);
    }
    ~TempFolder() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
    TempFolder(const TempFolder&) = delete;
    TempFolder& operator=(const TempFolder&) = delete;
    TempFolder(TempFolder&&) = delete;
    TempFolder& operator=(TempFolder&&) = delete;
};

// `name` of the real game folder in the temporary one: a hard link, else a copy.
void bring(const std::string& game_dir, const fs::path& to, const std::string& name) {
    fs::create_directories((to / name).parent_path());
    std::error_code error;
    fs::create_hard_link(fs::path(game_dir) / name, to / name, error);
    if (error) fs::copy_file(fs::path(game_dir) / name, to / name, fs::copy_options::overwrite_existing);
}

// The film with the codec of another edition: the tag in the header and the one of the stream.
Bytes film_with_unknown_codec() {
    Bytes film = small_film();
    const Bytes cvid = {'c', 'v', 'i', 'd'};
    for (auto at = std::search(film.begin(), film.end(), cvid.begin(), cvid.end()); at != film.end();
         at = std::search(at, film.end(), cvid.begin(), cvid.end())) {
        std::copy_n("IV50", 4, at);
    }
    return film;
}

Bytes film_cut_in_the_middle() {
    const Bytes film = small_film();
    return Bytes(film.begin(), film.begin() + static_cast<std::ptrdiff_t>(film.size() / 2));
}

// The log of the engine goes to a file in the folder of a test; afterwards it is moved out so the folder can go.
void move_the_log_out() {
    re::log_open((fs::temp_directory_path() / "funkflitzer_report.log").string());
}

// The two files that every edition has and the menus cannot do without.
void bring_the_needed(const std::string& game_dir, const fs::path& to) {
    bring(game_dir, to, "RCRacers.tbv");
    bring(game_dir, to, "Data/main.rbx");
}

// fs::is_empty trips the analyzer inside the header of Visual C++
std::ptrdiff_t entries(const fs::path& folder) {
    return std::distance(fs::directory_iterator(folder), fs::directory_iterator{});
}

// The whole game folder under another name: hard links, else copies.
void bring_all(const std::string& game_dir, const fs::path& to) {
    for (const auto& entry : fs::recursive_directory_iterator(game_dir))
        if (entry.is_regular_file()) bring(game_dir, to, fs::relative(entry.path(), game_dir).string());
}

// An environment variable of this process, which the programs it starts inherit.
void set_env(const char* name, const std::string& value) {
#ifdef _WIN32
    SetEnvironmentVariableW(fs::path(name).c_str(), fs::u8path(value).c_str());
    _wputenv_s(fs::path(name).c_str(), fs::u8path(value).c_str());  // what re::user_dir reads
#else
    setenv(name, value.c_str(), 1);
#endif
}

// The user folders of this process and its children lie below `home` as long as this lives, never the real ones.
struct FakeUser {
#ifdef _WIN32
    static constexpr const char* kName = "APPDATA";
#elif defined(__APPLE__)
    static constexpr const char* kName = "HOME";
#else
    static constexpr const char* kName = "XDG_CONFIG_HOME";
#endif
    std::string before;
    explicit FakeUser(const fs::path& home) {
        const char* was = std::getenv(kName);
        before = was ? was : "";
        set_env(kName, home.u8string());
    }
    ~FakeUser() { set_env(kName, before); }
    FakeUser(const FakeUser&) = delete;
    FakeUser& operator=(const FakeUser&) = delete;
    FakeUser(FakeUser&&) = delete;
    FakeUser& operator=(FakeUser&&) = delete;
};

// Takes the write right from a folder while it lives. Only an entry in the access list does that on Windows, the
// read-only attribute of a folder means nothing.
struct ReadOnlyFolder {
    fs::path path;
    explicit ReadOnlyFolder(fs::path folder) : path(std::move(folder)) { allow(false); }
    ~ReadOnlyFolder() { allow(true); }
    ReadOnlyFolder(const ReadOnlyFolder&) = delete;
    ReadOnlyFolder& operator=(const ReadOnlyFolder&) = delete;
    ReadOnlyFolder(ReadOnlyFolder&&) = delete;
    ReadOnlyFolder& operator=(ReadOnlyFolder&&) = delete;
    void allow(bool write) const {
#ifdef _WIN32
        // *S-1-1-0: everyone, by number as its name is translated
        const std::string command = "icacls \"" + path.string() + "\" " +
                                    (write ? "/remove:d *S-1-1-0" : "/deny *S-1-1-0:(WD,AD)") + " >NUL 2>&1";
        static_cast<void>(std::system(command.c_str()));
#else
        std::error_code ignored;
        fs::permissions(path, write ? fs::perms::owner_all : fs::perms::owner_read | fs::perms::owner_exec, ignored);
#endif
    }
};

}  // namespace

// A game has to run from any folder: the folder of the original is the given one, else the one the program lies in,
// else the current one, else the one the launcher or the setup wrote down.
RE_TEST(report_portable_rules) {
    std::set<std::string> games;
    const auto exists = [&games](const std::string& file) { return games.count(file) != 0; };
    const auto find = [&exists](const std::string& given, const std::string& remembered) {
        return funk::find_game_folder({"P/", "C", given, remembered}, exists);
    };
    games = {"P/Data/main.rbx", "C/Data/main.rbx"};
    check(find("G", "L").path == "G", "a given folder wins");
    check(find("", "L").path == "P/", "else the folder of the program, with or without a separator at its end");
    games = {"C/Data/main.rbx"};
    check(find("", "L").path == "C", "else the current folder");
    games = {};
    check(find("", "L").path == "L", "else the folder of the launcher");
    check(find("", "").path == "C", "else the current folder, so that the message names a folder");
    check(funk::find_game_folder({"", "C", "", ""}, exists).path == "C", "a program that cannot tell its folder");
    for (const auto& found : {find("G", "L"), find("", "L"), find("", "")})
        check(!found.reason.empty(), "every answer has a reason for the log");
}

#ifdef _WIN32
// The setup and older launchers wrote the game folder in the code page of the system; the programs now work in UTF-8.
RE_TEST(report_folder_names_ini_of_setup) {
    const TempFolder folder("ansi_ini");
    const std::string ini = (folder.path / "funkflitzer.ini").string();
    {
        // 0xDC: a letter with a mark in the code pages of Europe, alone no UTF-8
        std::ofstream(ini, std::ios::binary) << "[launcher]\r\ngame = E:\\\xDCmlaut\r\n";
    }
    const std::string old = funk::load_launcher_game(ini);
    check(old.size() > std::string("E:\\?mlaut").size() && old.find("mlaut") != std::string::npos,
          "the code page of the system is read as UTF-8: " + old);
    const std::string utf8 = std::string("E:\\") + kOddName;
    {
        std::ofstream(ini, std::ios::binary) << "[launcher]\r\ngame = " << utf8 << "\r\n";
    }
    check(funk::load_launcher_game(ini) == utf8, "UTF-8 stays as it is: " + funk::load_launcher_game(ini));
}
#endif

// A player's folders have umlauts, Cyrillic letters and spaces: the menus, a track and a save from such a folder.
RE_TEST_DATA(report_folder_names_game_loads) {
    const TempFolder folder(kOddName);
    bring_all(game_dir, folder.path);
    const std::string dir = folder.path.string();
    const funk::ui::MenuScreen screen(dir, "", nullptr, kNoIntro);
    std::string error;
    check(screen.ok(error), "Data/main.rbx loads: " + error);
    funk::Track track;
    check(funk::load_track(dir + "/Data", "frogpond", track, error), "a track loads: " + error);
    const funk::PlayerBook book(dir, dir + "/save");
    check(book.save(book.load(1)), "a player is saved");
    check(entries(folder.path / "save") > 0, "in the folder of that name");
}

// A player of another game could not reach the edges of the picture at 3440x1440. Every window shape, every zoom, the
// original's picture and ours: nothing lies outside the window, the click on a corner of the window lands on the
// picture or in the bars, and every corner of the page can be clicked.
RE_TEST(report_wide_screen) {
    const int sizes[][2] = {{3440, 1440}, {5120, 1440}, {2560, 1080}, {1920, 1080}, {800, 600}};
    for (const auto& size : sizes) {
        const int w = size[0], h = size[1];
        const std::string where = std::to_string(w) + "x" + std::to_string(h);

        const funk::Placement at = funk::place(w, h, 800, 600);
        check(at.x >= 0 && at.y >= 0 && at.x + at.width <= w && at.y + at.height <= h,
              where + ": the page lies inside the window");
        int px = -1, py = -1;
        const int corners[4][2] = {{0, 0}, {799, 0}, {0, 599}, {799, 599}};
        for (int i = 0; i < 4; ++i) {
            // the window pixels at the edges of the picture show the corners of the page
            const int wx = corners[i][0] == 0 ? at.x : at.x + at.width - 1;
            const int wy = corners[i][1] == 0 ? at.y : at.y + at.height - 1;
            check(funk::to_picture(at, wx, wy, 800, 600, px, py) && px == corners[i][0] && py == corners[i][1],
                  where + ": corner " + std::to_string(i) + " of the page can be clicked, hit " + std::to_string(px) +
                      "," + std::to_string(py));
        }
        // the corners of the window: a pixel of the page on its edge, or the bars; never a pixel beyond the page
        for (const int wx : {0, w - 1}) {
            for (const int wy : {0, h - 1}) {
                const bool hit = funk::to_picture(at, wx, wy, 800, 600, px, py);
                check(!hit || (px >= 0 && px < 800 && py >= 0 && py < 600),
                      where + ": a click in the corner of the window");
                // the bars begin where the picture ends: a window pixel next to the picture on the long side
                check(!hit || wx == at.x || wx == at.x + at.width - 1 || wy == at.y || wy == at.y + at.height - 1,
                      where + ": a corner of the window that hits the page is on its edge");
            }
        }

        for (const float zoom : {1.0f, 2.0f}) {
            const std::string name = where + ", zoom " + std::to_string(static_cast<int>(zoom));
            const bool original_mode = true;
            const funk::RaceView original = funk::window_view(w, h, 2400, 1800, zoom, original_mode);
            check(original.width * original.scale <= w + 0.5f && original.height * original.scale <= h + 0.5f,
                  name + ": the original's picture fits in the window");
            check(original.width == 800 && original.height == 600, name + ": the original shows 800x600");
            const funk::RaceView ours = funk::window_view(w, h, 2400, 1800, zoom, !original_mode);
            check(ours.width > 0 && ours.height > 0 && ours.width <= 2400 && ours.height <= 1800,
                  name + ": the view lies in the backdrop");
            // it covers the window, no black line at the right or the bottom edge
            check(ours.width * ours.scale >= w - 0.5f && ours.height * ours.scale >= h - 0.5f,
                  name + ": the view covers the window, " + std::to_string(ours.width) + "x" +
                      std::to_string(ours.height) + " at " + std::to_string(ours.scale));
        }
    }
}

// A game froze after weeks of uptime because it kept the time since the start of the system in a number of 32 bit with
// a fraction. Here the race loop takes a clock (tests/test_race_loop.cpp, report_long_uptime_race_loop); the menus
// count with a counter of 32 bit that wraps after 49.7 days.
RE_TEST(report_long_uptime) {
    check(funk::elapsed_ms(1016, 1000) == 16, "a normal difference");
    const std::uint32_t before_the_wrap = 0xFFFFFFF0u;  // 16 ms before the counter returns to 0
    check(funk::elapsed_ms(8, before_the_wrap) == 24, "across the wrap of the counter");
    check(funk::elapsed_ms(before_the_wrap, before_the_wrap) == 0, "no time has passed");
    // 28 days and a bit: far beyond what a float holds in milliseconds (2^24 ms are 4.6 hours)
    const std::uint32_t month = 28u * 24 * 3600 * 1000;
    check(funk::elapsed_ms(month + 16, month) == 16, "a step after 28 days");
}

// Films of another edition did not play. The player takes what is there: a film with a codec it does not know, a film
// that is cut off, no film. The menu reports that there is no film and goes on to the main page, no other program is
// started for a film (there is no call that starts one in the engine, the films have their own reader, data/avi.h).
RE_TEST(report_movies) {
    const Bytes good = small_film();
    funk::AviFilm film;
    std::string error;
    check(film.open({good.data(), good.size()}, error), "the small film opens: " + error);

    funk::Image picture;
    const Bytes unknown = film_with_unknown_codec();
    funk::AviFilm other;
    const bool opened = other.open({unknown.data(), unknown.size()}, error = "");
    // it opens, or it is refused with a message; a picture it cannot decode ends the film, it never crashes
    check(opened ? true : !error.empty(), "an unknown codec is refused with a message");
    int frames = 0;
    while (opened && frames < 100 && other.next_frame(picture)) ++frames;
    check(frames < 100, "a film of an unknown codec ends");

    const Bytes cut = film_cut_in_the_middle();
    funk::AviFilm half;
    const bool half_opened = half.open({cut.data(), cut.size()}, error = "");
    check(half_opened ? true : !error.empty(), "a film cut in the middle is refused with a message");
    frames = 0;
    while (half_opened && frames < 100 && half.next_frame(picture)) ++frames;
    check(frames < 100, "a cut film ends");
}

// The menu with a film that cannot play, in a game folder of the test: it says so in the log, reports no film and
// stays on the main page.
RE_TEST_DATA(report_movies_in_the_menu) {
    const Bytes unknown = film_with_unknown_codec();
    const Bytes cut = film_cut_in_the_middle();
    const struct {
        const char* name;
        const Bytes* film;
    } cases[] = {{"unknown codec", &unknown}, {"cut off", &cut}, {"empty file", nullptr}};
    for (const auto& c : cases) {
        const TempFolder folder("movie");
        bring_the_needed(game_dir, folder.path);
        write_file(folder.path / "Intro.avi", c.film ? *c.film : Bytes{});
        funk::ui::MenuScreen screen(folder.path.string(), "", nullptr, kWithIntro);
        std::string error;
        check(screen.ok(error), std::string(c.name) + ": the menus open: " + error);
        if (!screen.ok(error)) continue;
        screen.flow().session().play_intro_film = true;  // what the logos ask for
        screen.update({}, 16);
        // a film that opens may play; one that does not must not stop the menus
        for (int i = 0; i < 200 && screen.film_playing(); ++i) screen.update({}, 16);
        check(!screen.film_playing(), std::string(c.name) + ": the film is over or never began");
        screen.frame(800, 600);
        check(!screen.flow().page().empty(), std::string(c.name) + ": a page of the menus is shown");
    }

    // the real film
    funk::ui::MenuScreen screen(game_dir, "", nullptr, kWithIntro);
    std::string error;
    if (!fs::exists(fs::path(game_dir) / "Intro.avi") || !screen.ok(error)) return;
    screen.flow().session().play_intro_film = true;
    screen.update({}, 16);
    check(screen.film_playing(), "Intro.avi of the game folder plays");
    funk::AviFilm film;
    funk::Image first;
    check(film.load(game_dir + "/Intro.avi", error) && film.next_frame(first) && first.width > 0 && first.height > 0,
          "Intro.avi gives a first picture: " + error);
}

// A file that only some editions have stopped the start. What the engine needs: RCRacers.tbv and Data/main.rbx (the
// fonts are in main.rbx); what it does without and says so in the log: Intro.avi, the music tracks, the control files.
RE_TEST_DATA(report_other_edition) {
    const TempFolder folder("edition");
    bring_the_needed(game_dir, folder.path);
    const fs::path log = folder.path / "funkflitzer.log";
    re::log_open(log.string());
    {
        funk::audio::SoundSystem sound(folder.path.string(), funk::audio::Volumes{});
        funk::ui::MenuScreen screen(folder.path.string(), "", nullptr, kWithIntro);
        std::string error;
        check(screen.ok(error), "no film, no music, no control files, no game.ini: the menus open: " + error);
        if (screen.ok(error)) {
            screen.set_sound(&sound);
            screen.flow().session().play_intro_film = true;
            for (int i = 0; i < 20; ++i) screen.update({}, 16);
            const funk::Image shown = screen.frame(800, 600);
            check(shown.width == 800 && shown.height == 600, "the menus draw");
            check(!screen.film_playing(), "no film without Intro.avi");
            sound.play_menu_music();  // what follows the film
        }
    }
    move_the_log_out();
    const std::string text = slurp(log);
    check(text.find("no intro film") != std::string::npos, "the log names the film that is missing: " + text);
    check(text.find("control1.ini") != std::string::npos, "the log names the control file that is missing: " + text);
    check(text.find("music: track") != std::string::npos, "the log names the music that is missing: " + text);

    // without Data/main.rbx there is nothing to show: one message that names the file and says what to do
    const TempFolder none("edition_no_main");
    bring(game_dir, none.path, "RCRacers.tbv");
    const funk::ui::MenuScreen without(none.path.string(), "", nullptr, kWithIntro);
    std::string error;
    check(!without.ok(error), "no Data/main.rbx: no menus");
    check(error.find("main.rbx") != std::string::npos, "the message names the file: " + error);
    check(error.find("-game") != std::string::npos, "the message says what to do: " + error);
}

#ifdef FUNK_PROGRAM
namespace {

// Runs a program hidden in the folder `from` and returns its exit code; none when it does not end within a minute
// (then it is ended).
std::optional<int> run_program(const fs::path& program, const std::string& args, const fs::path& from,
                               const fs::path& home) {
#ifdef _WIN32
    static_cast<void>(home);  // only the Mac program writes there
    std::string command = "\"" + program.string() + "\" " + args;
    const std::string folder = from.string();
    STARTUPINFOA startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION process{};
    if (!CreateProcessA(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.c_str(), &startup,
                        &process))
        return std::nullopt;
    DWORD exit = 1;
    const bool ended = WaitForSingleObject(process.hProcess, 60000) == WAIT_OBJECT_0;
    if (ended) {
        GetExitCodeProcess(process.hProcess, &exit);
    } else {
        TerminateProcess(process.hProcess, 1);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    if (!ended) return std::nullopt;
    return static_cast<int>(exit);
#else
    const std::string command = "cd '" + from.string() + "' && HOME='" + home.string() +
                                "' SDL_AUDIODRIVER=dummy FUNKFLITZER_BACKGROUND=1 '" + program.string() + "' " + args +
                                " </dev/null >/dev/null 2>&1";
    const int status = std::system(command.c_str());
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;  // -1: ended by a signal, a crash
#endif
}

// funkflitzer.log of the program in `folder`: beside it, on the Mac in the Library of `home`.
fs::path log_of(const fs::path& folder, const fs::path& home) {
#ifdef __APPLE__
    static_cast<void>(folder);
    return home / "Library/Logs/funkflitzer.log";
#else
    static_cast<void>(home);
    return folder / "funkflitzer.log";
#endif
}

// The program as a player has it after unpacking: a copy of its own in `folder`.
fs::path program_in(const fs::path& folder) {
    const fs::path built = FUNK_PROGRAM;
    const fs::path copy = folder / built.filename();
    fs::create_directories(folder);
    if (fs::exists(copy)) return copy;
    std::error_code error;
    fs::create_hard_link(built, copy, error);
    if (error) fs::copy_file(built, copy, fs::copy_options::overwrite_existing);
    return copy;
}

// Starts the menus of the program in `folder` for two seconds from the empty folder `from` and returns what it wrote
// into its log; the run has to end well and leave `from` empty.
std::string start_from_elsewhere(const fs::path& folder, const std::string& args, const fs::path& from) {
    const fs::path home = from.parent_path() / "home";
    fs::create_directories(from);
    fs::create_directories(log_of(folder, home).parent_path());
    std::error_code ignored;
    fs::remove(log_of(folder, home), ignored);
    const std::optional<int> code =
        run_program(program_in(folder), args + " -menu -background -seconds 2 -size 800x600", from, home);
    const std::string text = slurp(log_of(folder, home));
    check(code == 0, "the program ends with 0, not " + std::to_string(code.value_or(-1)) + ": " + text);
    check(entries(from) == 0, "nothing is written into the folder it was started from");
    return text;
}

bool names_folder(const std::string& log, const fs::path& folder, const std::string& reason) {
    const std::size_t at = log.find("game folder: ");
    const std::string line = at == std::string::npos ? "" : log.substr(at, log.find('\n', at) - at);
    return line.find(folder.string()) != std::string::npos && line.find(reason) != std::string::npos;
}

#ifdef _WIN32
// The zip of tools/build_setup.py --portable in .local/bin, the last by name; a path that does not exist when there is
// none, so the case below is skipped.
const char* portable_zip() {
    static const std::string kZip = [] {
        const fs::path bin = fs::path(FUNK_REPO_ROOT) / ".local/bin";
        std::set<std::string> zips;
        std::error_code ignored;
        for (const auto& entry : fs::directory_iterator(bin, ignored)) {
            const std::string name = entry.path().filename().string();
            if (name.rfind("re-funkflitzer-", 0) == 0 && name.find("-portable.zip") != std::string::npos)
                zips.insert(name);
        }
        return (bin / (zips.empty() ? "re-funkflitzer-portable.zip" : *zips.rbegin())).string();
    }();
    return kZip.c_str();
}
#endif

}  // namespace

#ifdef _WIN32
// A player asked for a download without an installer. The zip unpacks to one folder and the game in it starts, with
// its log inside that folder and nothing in the one it was started from. A background run writes no funkflitzer.ini.
RE_TEST_CASE_(report_portable_zip, true, portable_zip()) {
    const TempFolder folder("zip");
    const fs::path tar = fs::path(std::getenv("SystemRoot")) / "System32/tar.exe";  // Windows 10 and later
    const std::optional<int> code =
        run_program(tar, std::string("-xf \"") + portable_zip() + "\"", folder.path, folder.path);
    check(code == 0, "tar unpacks " + std::string(portable_zip()));
    check(entries(folder.path) == 1, "one top folder");
    const fs::path unpacked = folder.path / "re-funkflitzer";
    for (const char* name :
         {"funkflitzer.exe", "re-funkflitzer-launcher.exe", "LICENSE.txt", "NOTICE.txt", "README.txt"})
        check(fs::exists(unpacked / name), std::string("in the zip: ") + name);
    if (code != 0 || !fs::exists(unpacked / "funkflitzer.exe")) return;  // else the build is copied in and passes

    const fs::path game = fs::absolute(game_dir);
    const std::string log = start_from_elsewhere(unpacked, "-data \"" + game.string() + "\"", folder.path / "from");
    check(names_folder(log, game, "command line"), "the unpacked game opens the folder: " + log);
}
#endif

// Players unpack the game anywhere and start it without the launcher: the original's folder given by hand, the program
// inside it, or the one the setup wrote down. Log (and settings) stay beside the program; a background run writes no
// ini.
RE_TEST_DATA(report_portable_game_runs_without_launcher) {
    const TempFolder folder("portable");
    const fs::path game = fs::absolute(game_dir);

    const fs::path unpacked = folder.path / "program";
    std::string log = start_from_elsewhere(unpacked, "-data \"" + game.string() + "\"", folder.path / "from");
    check(names_folder(log, game, "command line"), "-data names the folder: " + log);

    {
        std::ofstream(unpacked / "funkflitzer.ini") << "[launcher]\ngame = " << game.string() << "\n";
    }
    log = start_from_elsewhere(unpacked, "", folder.path / "from");
    check(names_folder(log, game, "launcher"), "without -data the folder of the setup counts: " + log);

    const fs::path inside = folder.path / "inside";
    bring_the_needed(game_dir, inside);
    log = start_from_elsewhere(inside, "", folder.path / "from");
    check(names_folder(log, inside, "beside the program"), "a program inside the game finds it: " + log);
}

// The same with umlauts, Cyrillic letters and spaces in the folders of the program and of the game.
RE_TEST_DATA(report_folder_names_program_finds_itself) {
    const TempFolder folder(kOddName);
    bring_the_needed(game_dir, folder.path / "game");
    std::string log = start_from_elsewhere(folder.path / "game", "", folder.path / "from");
    check(names_folder(log, folder.path / "game", "beside the program"), "it finds itself: " + log);

    const fs::path odd_game = folder.path / "game";
    log = start_from_elsewhere(folder.path / "program", "-data \"" + odd_game.string() + "\"", folder.path / "from");
    check(names_folder(log, odd_game, "command line"), "the folder arrives with all its letters: " + log);
    check(log.find("error: ") == std::string::npos, "and the game opens it: " + log);
}

// Installed under Program Files or on a read-only medium: settings and log go to the user folder, else beside the
// program.
RE_TEST(report_folder_names_no_write_rights) {
    constexpr bool kWritable = true;
    check(re::choose_data_dir("P", "U", !kWritable) == "U" && re::choose_data_dir("P", "U", kWritable) == "P",
          "the user folder only when the program folder cannot be written");

    const TempFolder root("no_write_rights");
    const fs::path program = root.path / "program", home = root.path / "home";
    program_in(program);
    const std::string settings = "[launcher]\r\ngame = nowhere\r\n";
    write_file(program / "funkflitzer.ini", Bytes(settings.begin(), settings.end()));
    fs::create_directories(log_of(program, home).parent_path());  // ~/Library/Logs, every Mac has it
    fs::create_directories(home);
    const FakeUser user(home);
    const fs::path data = fs::u8path(re::user_dir(funk::kAppId));
    check(data.u8string().rfind(home.u8string(), 0) == 0, "a test root, not the real user folder: " + data.u8string());

    funk::DataFolder chosen = funk::data_folder(program.u8string());
    check(chosen.dir == program.u8string() && !fs::exists(data), "writable: beside the program, " + chosen.dir);

    const ReadOnlyFolder locked(program);
    if (re::dir_writable(program.u8string())) return;  // root writes everywhere
    const std::optional<int> ended = run_program(
        program_in(program), "-game \"" + (root.path / "none").string() + "\" -menu -background", root.path, home);
    check(ended.has_value(), "the program ends");
    check(!fs::exists(program / "funkflitzer.log"), "nothing is written beside the program");
    check(slurp(data / "funkflitzer.ini") == settings, "the settings are in the user folder");
    chosen = funk::data_folder(program.u8string());
    check(fs::u8path(chosen.dir) == data && fs::u8path(chosen.ini) == data / "funkflitzer.ini", chosen.ini);
#ifdef __APPLE__
    const fs::path log = log_of(program, home);
#else
    const fs::path log = data / "funkflitzer.log";
#endif
    const std::string text = slurp(log);
    check(text.substr(0, text.find('\n')).find("cannot be written") != std::string::npos,
          "the first line says which folder and why: " + text);
}

// The game ended right after Play and nobody could say why. A start that cannot find the game folder ends with an exit
// code that says "refused" (not a crash), and funkflitzer.log, the file a player sends, says what it was: the build,
// the system, the folder it tried and the last step before the end.
RE_TEST(report_start_failure_log) {
    const fs::path home = fs::temp_directory_path() / "funkflitzer_report_start";
    const fs::path program = FUNK_PROGRAM;
    const fs::path log = log_of(program.parent_path(), home);
    fs::create_directories(log.parent_path());
    std::error_code ignored;
    fs::remove(log, ignored);
    const std::string missing = (fs::temp_directory_path() / "funkflitzer_report_no_such_game").string();
    const std::string args = "-game \"" + missing + "\" -menu -background -size 800x600";
    const std::optional<int> ended = run_program(program, args, program.parent_path(), home);
    check(ended.has_value(), "the program ends");
    const int code = ended.value_or(-1);
    const std::string text = slurp(log);
    fs::remove_all(home, ignored);
    check(code == 1, "the exit code is 1 (refused), not a crash: " + std::to_string(code));

    std::vector<std::string> lines;
    for (std::size_t from = 0; from < text.size();) {
        const std::size_t end = std::min(text.find('\n', from), text.size());
        lines.push_back(text.substr(from, end - from));
        from = end + 1;
    }
    check(lines.size() >= 4, "the log has lines: " + text);
    const auto at = [&](const char* word) {
        for (std::size_t i = 0; i < lines.size(); ++i)
            if (lines[i].find(word) != std::string::npos) return static_cast<int>(i);
        return -1;
    };
    check(at("funkflitzer ") == 0, "the first line is the version: " + text);
    check(at("system: ") >= 0 && at("system: ") < 3, "the system is in the first lines: " + text);
    check(at("game folder: ") >= 0 && at("game folder: ") < 4 &&
              text.find("funkflitzer_report_no_such_game") != std::string::npos,
          "the folder it tried is in the first lines: " + text);
    check(at("step: ") >= 0, "the last step before the end is in the log: " + text);
    check(at("error: ") > at("step: "), "the error comes after the step: " + text);
}
#endif

// GitHub issue 1 of this repository: __asm blocks of the original in src/. No code folder has inline assembly except
// our own x87 instructions, and no checked-in file has the type of a game file. The same rule is in
// tools/check_files.py.
#ifdef FUNK_REPO_ROOT
namespace {

bool is_word_char(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

// `word` in `text` as a whole word.
bool has_word(const std::string& text, const std::string& word) {
    for (std::size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
        const std::size_t end = at + word.size();
        if ((at == 0 || !is_word_char(text[at - 1])) && (end >= text.size() || !is_word_char(text[end]))) return true;
    }
    return false;
}

// The files of the code folders that have __asm or _emit as a word, " path:word" each; `files` counts the files read.
std::string inline_assembly(const fs::path& root, int& files) {
    static const std::set<std::string> kOwnAssembly = {"engine/sim/x87.cpp"};
    static const std::set<std::string> kCode = {".cpp", ".h", ".c", ".hpp", ".inl"};
    std::string found;
    for (const char* folder : {"src", "engine", "app", "launcher", "setup"}) {
        for (const auto& entry : fs::recursive_directory_iterator(root / folder)) {
            if (!entry.is_regular_file() || kCode.count(entry.path().extension().string()) == 0) continue;
            ++files;
            const std::string relative = fs::relative(entry.path(), root).generic_string();
            if (kOwnAssembly.count(relative) != 0) continue;
            const std::string text = slurp(entry.path());
            for (const std::string word : {"__asm", "_emit"})
                if (has_word(text, word)) found += " " + relative + ":" + word;
        }
    }
    return found;
}

// The files with the type of a game file, " path" each. The build folders and the history are not looked at.
std::string game_files(const fs::path& root, int& files) {
    static const std::set<std::string> kGameTypes = {".rbx", ".tbi", ".tbv", ".tba", ".tbb", ".tbf", ".bmx",
                                                     ".plx", ".zbx", ".avi", ".wav", ".exe", ".dll"};
    std::string found;
    for (fs::recursive_directory_iterator it(root), end; it != end; ++it) {
        const std::string name = it->path().filename().string();
        if (it->is_directory()) {
            if (name == ".local" || name == ".git" || name == ".tmp") it.disable_recursion_pending();
            continue;
        }
        ++files;
        std::string ext = it->path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (kGameTypes.count(ext) != 0) found += " " + fs::relative(it->path(), root).generic_string();
    }
    return found;
}

}  // namespace

RE_TEST(report_no_original_content) {
    const fs::path root = FUNK_REPO_ROOT;
    int code_files = 0, all_files = 0;
    const std::string assembly = inline_assembly(root, code_files);
    check(assembly.empty(), "inline assembly in:" + assembly);
    check(code_files > 100, "the code folders were found: " + std::to_string(code_files) + " files");
    const std::string game = game_files(root, all_files);
    check(game.empty(), "files of the type of a game file:" + game);
    check(all_files > 100, "the files were found: " + std::to_string(all_files));
}
#endif
