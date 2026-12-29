// The sound of Intro.avi where the player hears it: from the start of the menus over the logos into the film, not only
// the decoder (test_avi.cpp). Another rebuild shipped silent films because only its viewer had sound.
#ifdef _WIN32
#include <windows.h>
#endif

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "audio/sound_system.h"
#include "re/test.h"
#include "ui/menu_screen.h"

using re::test::check;

namespace {

std::string slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

}  // namespace

// The start of both programs (MenuScreen with the intro, then set_sound), the mix pulled at the pace of the steps.
RE_TEST_DATA(film_sound_is_mixed_after_the_logos) {
    if (!std::filesystem::exists(game_dir + "/Intro.avi")) return;
    funk::audio::SoundSystem sound(game_dir, funk::audio::Volumes{});
    funk::ui::MenuScreen screen(game_dir, "", nullptr, true);
    std::string error;
    check(screen.ok(error), "open: " + error);
    screen.set_sound(&sound);
    std::vector<std::int16_t> out(706 * 2);  // 16 ms
    const auto step = [&](const funk::WindowInput& input) {
        screen.update(input, 16);
        sound.mix(out.data(), out.size() / 2);
    };
    for (int i = 0; i < 2000 && !screen.film_playing(); ++i) step({});
    check(screen.film_playing(), "the film after the logos");
    for (int i = 0; i < 250; ++i) step({});  // four seconds
    const funk::audio::SoundSystem::FilmSound film = sound.film_sound();
    check(film.given > 30, "the whole sound of the film is handed over: " + std::to_string(film.given));
    check(film.mixed > 3.9 && film.mixed < 4.2, "it is mixed as long as it plays: " + std::to_string(film.mixed));
    check(film.peak > 1000, "and it is not silence: " + std::to_string(film.peak));

    funk::WindowInput key;
    key.keys.push_back({0x20, ' ', false, false});
    step(key);
    check(!screen.film_playing() && !sound.film_playing(), "a key ends the picture and the sound");
}

// The Windows program is not linked into the tests: its source has to hand the sound to the menus that play the film.
RE_TEST(film_sound_is_wired_in_the_windows_program) {
    const std::string source = slurp(FUNK_MAIN_CPP);
    const std::size_t screen = source.find("MenuScreen screen(o.game, save, &runner, !settings.skip_intro)");
    const std::size_t sound = source.find("screen.set_sound(sound.get())");
    const std::size_t loop = source.find("screen.update(");
    check(screen != std::string::npos && sound != std::string::npos && loop != std::string::npos,
          "main.cpp makes the menus with the intro, gives them the sound and runs them");
    check(screen < sound && sound < loop, "in this order");
}

#ifdef FUNK_PROGRAM
namespace {

// Runs the program hidden for 25 s (a debug build needs about 15 to reach the film); false when it does not end with 0
// within a minute (then it is ended).
bool run_hidden(const std::string& game_dir, const std::filesystem::path& home) {
    const std::string args = "-game \"" + std::filesystem::absolute(game_dir).string() +
                             "\" -menu -original -background -size 800x600 -seconds 25";
#ifdef _WIN32
    static_cast<void>(home);  // only the Mac program writes there
    std::string command = "\"" FUNK_PROGRAM "\" " + args;
    STARTUPINFOA startup{};
    startup.cb = sizeof startup;
    PROCESS_INFORMATION process{};
    if (!CreateProcessA(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process))
        return false;
    DWORD code = 1;
    if (WaitForSingleObject(process.hProcess, 60000) == WAIT_OBJECT_0) {
        GetExitCodeProcess(process.hProcess, &code);
    } else {
        TerminateProcess(process.hProcess, 1);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return code == 0;
#else
    const std::string command =
        "HOME='" + home.string() + "' SDL_AUDIODRIVER=dummy '" FUNK_PROGRAM "' " + args + " </dev/null >/dev/null 2>&1";
    return std::system(command.c_str()) == 0;
#endif
}

}  // namespace

// The program itself, hidden and without a device: its log says what of the film reached the mix.
RE_TEST_DATA(film_sound_of_the_real_program) {
    if (!std::filesystem::exists(game_dir + "/Intro.avi")) return;
    namespace fs = std::filesystem;
    const fs::path home = fs::temp_directory_path() / "funkflitzer_film_sound";
#ifdef __APPLE__
    const fs::path log = home / "Library/Logs/funkflitzer.log";
#else
    const fs::path log = fs::path(FUNK_PROGRAM).parent_path() / "funkflitzer.log";
#endif
    fs::create_directories(log.parent_path());
    fs::remove(log);
    check(run_hidden(game_dir, home), "the program runs and ends");
    const std::string text = slurp(log.string());
    fs::remove_all(home);
    const std::size_t at = text.find("film sound: ");
    check(at != std::string::npos, "the log has the line of the film: " + text);
    if (at == std::string::npos) return;
    double given = 0, mixed = 0;
    int peak = 0;
    check(std::sscanf(text.c_str() + at, "film sound: %lf s given, %lf s mixed, peak %d", &given, &mixed, &peak) == 3,
          "the line can be read");
    check(given > 30 && mixed > 1 && peak > 1000, text.substr(at, text.find('\n', at) - at));
}
#endif
