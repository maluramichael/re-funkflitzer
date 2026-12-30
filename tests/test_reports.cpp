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
#include <set>
#include <string>
#include <vector>

#include "audio/sound_system.h"
#include "core/elapsed.h"
#include "data/avi.h"
#include "gfx/letterbox.h"
#include "gfx/view.h"
#include "re/log.h"
#include "re/test.h"
#include "small_files.h"
#include "ui/menu_screen.h"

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
    explicit TempFolder(const std::string& name) : path(fs::temp_directory_path() / ("funkflitzer_report_" + name)) {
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

}  // namespace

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
        int sx[4], sy[4];
        const int corners[4][2] = {{0, 0}, {799, 0}, {0, 599}, {799, 599}};
        for (int i = 0; i < 4; ++i) {
            // the window pixels at the edges of the picture show the corners of the page
            const int wx = corners[i][0] == 0 ? at.x : at.x + at.width - 1;
            const int wy = corners[i][1] == 0 ? at.y : at.y + at.height - 1;
            sx[i] = wx;
            sy[i] = wy;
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

// Runs the program with a folder that does not exist, hidden; false when it does not end within a minute (then it is
// ended). `code` is its exit code.
bool run_with_missing_folder(const std::string& folder, const fs::path& home, int& code) {
    const std::string args = "-game \"" + folder + "\" -menu -background -size 800x600";
#ifdef _WIN32
    static_cast<void>(home);
    std::string command = "\"" FUNK_PROGRAM "\" " + args;
    STARTUPINFOA startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION process{};
    if (!CreateProcessA(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process))
        return false;
    DWORD exit = 1;
    const bool ended = WaitForSingleObject(process.hProcess, 60000) == WAIT_OBJECT_0;
    if (ended) {
        GetExitCodeProcess(process.hProcess, &exit);
    } else {
        TerminateProcess(process.hProcess, 1);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    code = static_cast<int>(exit);
    return ended;
#else
    const std::string command = "HOME='" + home.string() +
                                "' SDL_AUDIODRIVER=dummy FUNKFLITZER_BACKGROUND=1 '" FUNK_PROGRAM "' " + args +
                                " </dev/null >/dev/null 2>&1";
    const int status = std::system(command.c_str());
    code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;  // -1: ended by a signal, a crash
    return true;
#endif
}

}  // namespace

// The game ended right after Play and nobody could say why. A start that cannot find the game folder ends with an exit
// code that says "refused" (not a crash), and funkflitzer.log, the file a player sends, says what it was: the build,
// the system, the folder it tried and the last step before the end.
RE_TEST(report_start_failure_log) {
    const fs::path home = fs::temp_directory_path() / "funkflitzer_report_start";
#ifdef __APPLE__
    const fs::path log = home / "Library/Logs/funkflitzer.log";
#else
    const fs::path log = fs::path(FUNK_PROGRAM).parent_path() / "funkflitzer.log";
#endif
    fs::create_directories(log.parent_path());
    std::error_code ignored;
    fs::remove(log, ignored);
    const std::string missing = (fs::temp_directory_path() / "funkflitzer_report_no_such_game").string();
    int code = -1;
    check(run_with_missing_folder(missing, home, code), "the program ends");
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
