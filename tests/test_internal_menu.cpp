// The F10 menu (ui/internal_menu.h): the teleporter into every track, what it leaves alone, and the program itself
// driven with window messages.
#ifdef _WIN32
#include <windows.h>
#endif

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "re/menu_standard.h"
#include "re/test.h"
#include "re/vk.h"
#include "sim/race_sim.h"
#include "ui/menu_screen.h"
#include "world/track.h"

using re::test::check;

namespace {

struct Recorder : funk::RaceRunner {
    std::vector<funk::RaceSetup> races;
    funk::RaceResult run(const funk::RaceSetup& setup) override {
        races.push_back(setup);
        return {};  // left at once, as the player with Escape
    }
};

// The menus with the F10 menu and a player at the keys.
struct Rig {
    Recorder races;
    std::string save = (std::filesystem::temp_directory_path() / "funkflitzer_internal_menu").string();
    funk::Settings settings;
    std::set<int> held;
    funk::ui::MenuScreen screen;

    Rig(const std::string& game_dir, bool cheats, bool original = false, bool allowed = true)
        : screen(game_dir, fresh(save), &races) {
        std::string error;
        check(screen.ok(error), "open: " + error);
        settings.cheats = cheats;
        settings.original = original;
        funk::ui::InternalHost host;
        host.settings = [this] { return settings; };
        host.apply = [this](const funk::Settings& s) { settings = s; };
        screen.enable_internal_menu(std::move(host), allowed);
        screen.flow().session().key_down = [this](int vk) { return held.count(vk) != 0; };
    }
    ~Rig() { fresh(save); }
    Rig(const Rig&) = delete;
    Rig& operator=(const Rig&) = delete;
    Rig(Rig&&) = delete;
    Rig& operator=(Rig&&) = delete;

    static std::string fresh(const std::string& folder) {
        std::filesystem::remove_all(folder);
        return folder;
    }
    void send(int vk) {
        funk::WindowInput input;
        input.keys.push_back({vk, 0, false, false});
        screen.update(input, 16);
    }
    void press(std::initializer_list<int> keys) {
        for (const int vk : keys) send(vk);
    }
    std::string selected() { return screen.internal()->selected(); }
};

constexpr int kF10 = re::kVkF10, kUp = re::kVkUp, kDown = re::kVkDown, kRight = re::kVkRight, kLeft = re::kVkLeft,
              kEnter = re::kVkReturn, kEsc = re::kVkEscape, kPageUp = re::kVkPrior, kPageDown = re::kVkNext;

}  // namespace

RE_TEST_DATA(internal_menu_follows_the_family_standard) {
    const bool cheats = true;
    Rig rig(game_dir, cheats);
    const std::vector<re::menu::Entry>& rows = rig.screen.internal()->entries();
    for (const std::string& problem : re::menu::standard_problems(rows.data(), rows.size())) check(false, problem);
    for (const re::menu::Entry& row : rows)  // the check skips developer rows: the teleporter by hand
        check(row.developer == (std::string(row.tab) == re::menu::kTabCheats), std::string("tab of ") + row.id);
}

RE_TEST_DATA(internal_menu_teleports) {
    Rig rig(game_dir, true);
    rig.press({kF10, kPageUp});
    check(rig.selected().rfind("Cheats/track = ", 0) == 0, "the teleporter is on the tab Cheats: " + rig.selected());
    rig.press({kRight, kDown, kDown, kRight, kRight, kDown, kEnter});  // second track, everything
    check(rig.races.races.size() == 1, "one race");
    const funk::RaceSetup& race = rig.races.races[0];
    check(race.track == "UNDERCON" && !race.track_title.empty(), "the second track: " + race.track);
    check(race.kind == funk::RaceKind::Single && race.entries.size() > 1, "against the computer");
    for (const funk::RacerEntry& e : race.entries)
        if (e.human) check(e.tires == 4 && e.shocks == 4 && e.motor == 4, "everything");
    check(!rig.screen.internal()->is_open(), "the menu is gone");
    check(!std::filesystem::exists(rig.save), "a jump writes nothing");

    // as in a new game, and another car
    rig.press({kF10, kUp, kRight, kRight, kUp, kRight, kRight, kDown, kDown, kEnter});  // kit, car, start
    check(rig.races.races.size() == 2, "a second race");
    for (const funk::RacerEntry& e : rig.races.races[1].entries)
        if (e.human)
            check(e.vehicle == 2 && e.tires == 0 && e.motor == 0, "stadium truck: " + std::to_string(e.vehicle));
}

RE_TEST_DATA(internal_menu_reaches_every_track_and_each_one_loads) {
    const std::vector<funk::TrackInfo> tracks = funk::game_tracks(game_dir);
    check(tracks.size() >= 8, "tracks of the game folder: " + std::to_string(tracks.size()));
    Rig rig(game_dir, true);
    rig.press({kF10, kPageUp, kDown, kDown, kDown, kEnter});
    for (std::size_t i = 1; i < tracks.size(); ++i)
        rig.press({kF10, kUp, kUp, kUp, kRight, kDown, kDown, kDown, kEnter});
    check(rig.races.races.size() == tracks.size(), "a race for every track: " + std::to_string(rig.races.races.size()));
    for (std::size_t i = 0; i < rig.races.races.size(); ++i) {
        const funk::RaceSetup& setup = rig.races.races[i];
        check(setup.track == tracks[i].name, "in order: " + setup.track);
        std::string error;
        funk::Track track;
        funk::sim::RaceSim sim;
        funk::sim::SimOptions options;
        options.game_dir = game_dir;
        options.track = setup.track;
        check(funk::load_track(game_dir + "/Data", setup.track, track, error) && sim.load(options, error),
              setup.track + " loads: " + error);
    }
}

RE_TEST_DATA(internal_menu_teleporter_needs_cheats_and_the_menu_a_player) {
    for (const bool original : {false, true}) {
        Rig rig(game_dir, original, original);  // without cheats, and cheats in original mode
        rig.press({kF10, kPageUp});
        check(rig.selected().rfind("Controls/", 0) == 0, "no teleporter: " + rig.selected());
        rig.press({kEsc});
        check(rig.selected() == "closed", "Escape closes");
    }
    Rig hidden(game_dir, true, false, false);
    hidden.press({kF10});
    check(!hidden.screen.internal()->is_open(), "stays shut unseen");
}

RE_TEST_DATA(internal_menu_keys_change_settings_and_do_not_reach_the_game) {
    Rig rig(game_dir, false);
    // the key that closes is held down and repeats: the page under the menu does not see it
    rig.held = {kF10};
    rig.press({kF10, kF10});
    check(rig.screen.internal()->is_open(), "a repeat of F10 does not close it");
    rig.held = {kEsc};
    rig.press({kEsc});
    check(rig.screen.internal()->swallows(kEsc), "Escape held");
    for (int i = 0; i < 5; ++i) rig.press({kEsc});
    for (int i = 0; i < 20; ++i) rig.screen.update({}, 16);
    check(!rig.screen.flow().dialog_open() && !rig.screen.flow().quit(), "no exit dialog from the held Escape");
    rig.held.clear();
    check(!rig.screen.internal()->swallows(kEsc), "released");

    // another key, then the sound and the keys of player 1
    rig.press({kF10, kLeft});
    check(rig.settings.menu_key == "F9", "menu key: " + rig.settings.menu_key);
    rig.press({kF10});
    check(rig.screen.internal()->is_open(), "the old key no longer closes");
    rig.press({kPageDown, kPageDown, kLeft});
    check(rig.settings.sound.master == 95, "master: " + std::to_string(rig.settings.sound.master));
    rig.press({kDown, kLeft});
    check(rig.settings.sound.sound == 95, "sound: " + std::to_string(rig.settings.sound.sound));
    check(rig.screen.flow().session().prefs.sound_volume == 95, "the option page shows it too");
    // a key takes over from the mouse and leaves the other keys
    funk::ControlBindings& bindings = rig.screen.flow().session().bindings[0];
    bindings.device = funk::kMouseDevice;
    rig.press({kPageDown, kEnter, 'K'});
    check(bindings.device == funk::kKeyboardDevice && bindings.active_words(funk::DriveControl::kAccelerate) == "K",
          "P1 accelerate is K: " + rig.selected());
    check(bindings.active_words(funk::DriveControl::kBrake) == "S", "the brake stays");
    check(std::filesystem::exists(rig.save + "/control1.ini"), "kept in the save folder");
}

RE_TEST_DATA(internal_menu_sets_the_performance_display) {
    Rig rig(game_dir, false);
    rig.press({kF10, kPageDown, kUp, kUp, kRight});  // the picture tab, from its end
    check(rig.settings.display.performance == re::perf::Level::Small, rig.selected());
    rig.press({kDown, kRight});
    check(rig.settings.display.performance_corner == re::perf::Corner::BottomLeft, rig.selected());
    rig.settings.display.performance = re::perf::Level::Detailed;  // as Ctrl+F11 does while the menu is open
    rig.press({kUp});
    check(rig.selected() == "Picture/performance_display = detailed", rig.selected());
}

#if defined(FUNK_PROGRAM) && defined(_WIN32)
namespace {

struct Program {
    PROCESS_INFORMATION process{};
    HWND window = nullptr;
    std::filesystem::path log = std::filesystem::path(FUNK_PROGRAM).parent_path() / "funkflitzer.log";

    explicit Program(const std::string& game_dir) {
        std::filesystem::remove(log);
        SetEnvironmentVariableA("FUNKFLITZER_MENU_TEST", "1");
        std::string command = "\"" FUNK_PROGRAM "\" -game \"" + std::filesystem::absolute(game_dir).string() +
                              "\" -menu -cheats -background -size 800x600";
        STARTUPINFOA startup{};
        startup.cb = sizeof startup;
        check(CreateProcessA(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process),
              "start the program");
        SetEnvironmentVariableA("FUNKFLITZER_MENU_TEST", nullptr);
    }
    ~Program() {
        if (!process.hProcess) return;
        if (WaitForSingleObject(process.hProcess, 0) != WAIT_OBJECT_0) TerminateProcess(process.hProcess, 1);
        WaitForSingleObject(process.hProcess, 10000);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    Program(const Program&) = delete;
    Program& operator=(const Program&) = delete;
    Program(Program&&) = delete;
    Program& operator=(Program&&) = delete;

    std::string text() const {
        std::ifstream in(log, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }
    std::size_t count(const std::string& what) const {
        const std::string all = text();
        std::size_t n = 0;
        for (std::size_t at = all.find(what); at != std::string::npos; at = all.find(what, at + 1)) ++n;
        return n;
    }
    // Waits up to 40 s for the n-th such line.
    bool logged(const std::string& what, std::size_t n = 1) const {
        for (int i = 0; i < 800; ++i) {
            if (count(what) >= n) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        return false;
    }
    void find_window() {
        for (int i = 0; i < 200 && !window; ++i) {
            for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, nullptr, L"Funk-Flitzer")) != nullptr;) {
                DWORD id = 0;
                GetWindowThreadProcessId(w, &id);
                if (id == process.dwProcessId) window = w;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
    void post(UINT message, WPARAM wp, LPARAM lp = 1) const {
        PostMessageW(window, message, wp, lp);
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }
    // F10 comes as a system key, as from a keyboard.
    void press(std::initializer_list<int> keys) const {
        for (const int vk : keys) {
            const bool system = vk == VK_F10;
            post(system ? WM_SYSKEYDOWN : WM_KEYDOWN, static_cast<WPARAM>(vk));
            post(system ? WM_SYSKEYUP : WM_KEYUP, static_cast<WPARAM>(vk), static_cast<LPARAM>(0xC0000001u));
        }
    }
};

}  // namespace

// From the main menu into a race, from that race into another, and Escape closing the menu does not end the race.
RE_TEST_DATA(internal_menu_teleports_in_the_real_program) {
    Program program(game_dir);
    program.find_window();
    check(program.window != nullptr, "the window");
    check(program.logged("menu page MainMenu.tbi"), "the main menu: " + program.text());

    program.press({VK_F10, VK_PRIOR, VK_RIGHT, VK_DOWN, VK_DOWN, VK_DOWN, VK_RETURN});
    check(program.logged("race UNDERCON: "), "from the main menu: " + program.text());

    program.press({VK_F10, VK_UP, VK_UP, VK_UP, VK_RIGHT, VK_DOWN, VK_DOWN, VK_DOWN, VK_RETURN});
    check(program.logged("race HILLBILLY: "), "from a race: " + program.text());
    check(program.count("race UNDERCON: ") == 2, "the race before was left, its pictures are logged");

    // The menu logs its row once per picture, keys of one picture give one line: a slow build (Debug) has fewer lines,
    // so count before each key.
    const std::size_t opened = program.count("internal menu: Cheats/go");
    program.press({VK_F10});
    check(program.logged("internal menu: Cheats/go", opened + 1), "open in the second race: " + program.text());
    const std::size_t closed = program.count("internal menu: closed");
    program.post(WM_KEYDOWN, VK_ESCAPE);
    program.post(WM_KEYDOWN, VK_ESCAPE, static_cast<LPARAM>(0x40000001u));  // held down
    program.post(WM_KEYUP, VK_ESCAPE, static_cast<LPARAM>(0xC0000001u));
    check(program.logged("internal menu: closed", closed + 1), "Escape closed the menu: " + program.text());
    const std::size_t reopened = program.count("internal menu: Cheats/go");
    program.press({VK_F10});
    check(program.logged("internal menu: Cheats/go", reopened + 1), "and it opens again: " + program.text());
    check(program.count("race HILLBILLY: ") == 1, "the race still runs: " + program.text());

    PostMessageW(program.window, WM_CLOSE, 0, 0);
    DWORD code = 1;
    check(WaitForSingleObject(program.process.hProcess, 30000) == WAIT_OBJECT_0, "the program ends");
    GetExitCodeProcess(program.process.hProcess, &code);
    check(code == 0, "with 0");
}
#endif
