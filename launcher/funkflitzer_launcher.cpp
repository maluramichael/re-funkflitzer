#include "funkflitzer_launcher.h"

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <CoreGraphics/CoreGraphics.h>
#else
#include <SDL.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <set>
#include <sstream>
#include <utility>

#include "core/folders.h"
#include "core/settings.h"
#include "data/controls.h"
#include "platform/cd_drive.h"
#include "re/launcher/performance.h"
#include "re/log.h"

extern const unsigned char funk_launcher_title[], funk_launcher_lettering[], funk_launcher_spine[],
    funk_launcher_icon[];
extern const unsigned int funk_launcher_title_size, funk_launcher_lettering_size, funk_launcher_spine_size,
    funk_launcher_icon_size;

namespace funk::launcher {

using namespace re::launcher;
namespace ui = re::launcher::ui;
using re::launcher::IniFile;  // not the reader of the engine (data/inifile.h)

namespace {

ui::Theme colours() {
    ui::Theme t;  // the Funkflitzer column of the design (re-playbook, chapter 11); the rest is anvil's default
    t.table = ui::rgb(0xFFD02E);
    return t;
}

// A value of funkflitzer.ini [display] or [sound] as the engine writes it, "" for a key it does not know.
std::string setting(const Settings& settings, const std::string& section, const std::string& key) {
    for (const SettingLine& line : setting_lines(settings))
        if (line.section == section && line.key == key) return line.value;
    return std::string();
}

// The sizes of the display modes, each once, smallest first.
std::vector<Choice> window_sizes() {
    std::set<std::pair<int, int>> sizes = {{DisplaySettings{}.width, DisplaySettings{}.height}};
#ifdef _WIN32
    DEVMODEW mode = {};
    mode.dmSize = sizeof(mode);
    for (DWORD i = 0; EnumDisplaySettingsW(nullptr, i, &mode); ++i) {
        const int w = static_cast<int>(mode.dmPelsWidth), h = static_cast<int>(mode.dmPelsHeight);
        if (w >= 640 && h >= 480) sizes.emplace(w, h);
    }
#elif defined(__APPLE__)
    if (CFArrayRef all = CGDisplayCopyAllDisplayModes(CGMainDisplayID(), nullptr)) {
        for (CFIndex i = 0; i < CFArrayGetCount(all); ++i) {
            const auto mode = static_cast<CGDisplayModeRef>(const_cast<void*>(CFArrayGetValueAtIndex(all, i)));
            const int w = static_cast<int>(CGDisplayModeGetWidth(mode)),
                      h = static_cast<int>(CGDisplayModeGetHeight(mode));
            if (w >= 640 && h >= 480) sizes.emplace(w, h);
        }
        CFRelease(all);
    }
#else
    // Asked before the launcher has a window, so SDL's video is started for this alone.
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) {
        SDL_DisplayMode mode;
        for (int i = 0; SDL_GetDisplayMode(0, i, &mode) == 0; ++i)
            if (mode.w >= 640 && mode.h >= 480) sizes.emplace(mode.w, mode.h);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
#endif
    std::vector<Choice> out;
    out.reserve(sizes.size());
    for (const auto& s : sizes)
        out.push_back({std::to_string(s.first) + "x" + std::to_string(s.second),
                       std::to_string(s.first) + " x " + std::to_string(s.second)});
    return out;
}

// The controls of a player: the key in [Keyboard] of control<n>.ini, which is also the label.
struct Action {
    const char* id;
    const char* key;
    const char* label;
    std::vector<int> KeyBindings::* keys;
};
const Action kActions[] = {{"accelerate", "Accelerate", "Accelerate", &KeyBindings::accelerate},
                           {"brake", "Brake", "Brake", &KeyBindings::brake},
                           {"left", "TurnLeft", "Turn left", &KeyBindings::turn_left},
                           {"right", "TurnRight", "Turn right", &KeyBindings::turn_right},
                           {"fire", "Fire", "Fire", &KeyBindings::fire}};
constexpr int kPlayers = 2;

std::string control_id(int player, const Action& action) {
    return "p" + std::to_string(player) + "_" + action.id;
}

std::string control_ini(int player) {
    return "control" + std::to_string(player);
}

#ifdef _WIN32
const char* const kOnlyVideo = "Only with a video.";

std::string needs_video(const re::launcher::Model& m) {
    return m.value("record").empty() ? kOnlyVideo : "";
}
#endif

// A display setting only the Windows program reads (app/main_sdl.cpp has its own window and renderer).
void windows_only(Control& c) {
#ifdef _WIN32
    static_cast<void>(c);
#else
    c.disabled_when([](const re::launcher::Model&) { return "Only in the Windows program."; });
#endif
}

}  // namespace

std::string Box::key_name(const ui::KeyInput& input) const {
    return reserved_key(input.code) ? std::string() : funk::key_name(input.code);
}

Info info() {
    return {"funkflitzer", "Funk-Flitzer", FUNKFLITZER_VERSION, "FUNKFLITZER", {"funkflitzer"}, true};
}

ui::Theme theme() {
    ui::Theme t = colours();
    ui::decode_png(funk_launcher_title, funk_launcher_title_size, &t.title);
    ui::decode_png(funk_launcher_lettering, funk_launcher_lettering_size, &t.lettering);
    ui::decode_png(funk_launcher_spine, funk_launcher_spine_size, &t.spine);
    ui::decode_png(funk_launcher_icon, funk_launcher_icon_size, &t.icon);
    t.name = "Funk-Flitzer";
    t.folder_hint = "The original game, with its Data folder.";
    t.piece_lines["sound"] = "Volumes, CD music";
    t.piece_lines["controls"] = "Keys of both players";
    return t;
}

void Launcher::declare() {
    texts.language = "en";  // the labels of this game have no other language yet, a mix of two reads badly
    IniSpec ini{"game", "funkflitzer.ini"};
    ini.ansi = true;  // the engine and the setup use the ANSI functions
#ifdef _WIN32
    // In UTF-8 (launcher.manifest, as the engine) the values are written as they are; read_value converts the ones of
    // the setup and of older launchers.
    ini.ansi = GetACP() != CP_UTF8;
#endif
    ini.beside_only = true;  // the engine reads no other place
    add_ini(ini);

    const Settings defaults;
    const auto stored = [&](const char* page, Kind kind, const char* key, const char* label,
                            const char* section) -> Control& {
        Control& c = model.add(page, kind, key, label);
        c.stored("game", section, key);
        return c.with_default(setting(defaults, section, key));
    };

    model.add("", Kind::Path, "game_dir", "Game folder").stored("game", "launcher", "game").as_switch("-game");

    model.add_page("game", "Game");
    stored("game", Kind::Check, "skip_intro", "Skip the intro films", "display")
        .disabled_when(
            [](const re::launcher::Model& m) { return m.checked("original") ? "Original mode plays the films." : ""; });
    stored("game", Kind::Check, "original", "Original mode", "display")
        .with_help("The intro films, no gamepad, nothing the engine adds.");
    model.add("game", Kind::Path, "save_dir", "Save folder")
        .with_help("Players and keys. Empty: the folder save next to the game program.")
        .stored("game", "launcher", "save")
        .as_switch("-save");

    Control& menu_key = stored("game", Kind::Choice, "menu_key", "Menu key", "display");
    for (int i = 1; i <= 12; ++i) menu_key.choices.push_back({"F" + std::to_string(i), "F" + std::to_string(i)});
    menu_key.with_help("Opens the settings while the game runs.");

    model.add_page("picture", "Picture");
    stored("picture", Kind::Choice, "window", "Window mode", "display")
        .with_choices({{"windowed", "Windowed"}, {"borderless", "Borderless fullscreen"}});
    Control& size = model.add("picture", Kind::Choice, "window_size", "Window size");
    size.with_choices(window_sizes())
        .with_default(setting(defaults, "display", "width") + "x" + setting(defaults, "display", "height"))
        .stored_size("game", "display", "width", "height")
        .disabled_when([](const re::launcher::Model& m) {
            return m.value("window") == "borderless" ? "Borderless fills the screen." : "";
        })
        .with_check([](const re::launcher::Model&, const std::string& v) {
            int w = 0, h = 0;
            return parse_size(v, &w, &h) && w >= 320 && h >= 320 ? std::string()
                                                                 : "Window size: width x height, each from 320.";
        });
    size.editable = true;
    Control& renderer = stored("picture", Kind::Choice, "renderer", "Renderer", "display")
                            .with_choices({{"auto", "Automatic"}, {"d3d9", "Direct3D 9"}, {"gdi", "GDI (software)"}});
    windows_only(renderer);
    Control& zoom = stored("picture", Kind::Choice, "zoom", "Zoom", "display");
    for (const char* value : {"0.5", "0.75", "1", "1.25", "1.5", "2", "3", "4"}) zoom.choices.push_back({value, value});
    zoom.editable = true;
    zoom.with_help("Of the race view, 0.25 to 8. 1 is the original's scale.")
        .with_check([](const re::launcher::Model&, const std::string& v) {
            char* end = nullptr;
            const double z = std::strtod(v.c_str(), &end);
            return !v.empty() && *end == '\0' && z >= 0.25 && z <= 8.0 ? std::string()
                                                                       : "Zoom: a number from 0.25 to 8.";
        });
    stored("picture", Kind::Choice, "borders", "Borders around the menus", "display")
        .with_choices({{"blur", "Blurred picture"}, {"black", "Black"}});
    stored("picture", Kind::Check, "vsync", "Wait for the screen (VSync)", "display");
    re::launcher::add_performance_display(model, "picture", "game", "display");

    model.add_page("sound", "Sound");
    const char* const volumes[][2] = {{"sound_volume", "Sound effects (menus)"},
                                      {"engine_volume", "Engine sounds"},
                                      {"announcer_volume", "Announcer"},
                                      {"music_volume", "Music"}};
    for (const auto& v : volumes)
        stored("sound", Kind::Slider, v[0], v[1], "sound").with_range(0, 100, 5).in_group("Volumes");
    const char* const cd = "Music from the game CD";
    Control& cue = model.add("sound", Kind::Path, "music_cue", "CD image (.cue)");
    cue.in_group(cd).with_help("Empty: the CD in the drive.");
    cue.path_kind = PathKind::OpenFile;
    cue.filter = "CD image|*.cue";
    model.add("sound", Kind::Button, "music_cd", "Copy music from CD")
        .in_group(cd)
        .with_help("Into the music folder of the game. Tracks that are there stay.")
        .disabled_when([this](const re::launcher::Model&) {
            return folder_state().ok ? "" : "No game data: choose the game folder first.";
        });
    model.find("music_cd")->long_running = true;
    model.add("sound", Kind::Message, "music_report", "").in_group(cd).shown_when([](const re::launcher::Model& m) {
        return !m.value("music_report").empty();
    });

    model.add_page("controls", "Controls");
    for (int player = 1; player <= kPlayers; ++player) {
        // Only so that read_value is asked: the engine reads and writes these files itself (ini_allowed, save).
        add_ini({control_ini(player), control_ini(player) + ".ini"});
        for (const Action& action : kActions) {
            Control& c = model.add("controls", Kind::Keys, control_id(player, action), action.label);
            c.in_group("Player " + std::to_string(player)).stored(control_ini(player), "Keyboard", action.key);
            c.max_keys = 1;     // a chord ("Control 1") is one binding
            c.separator = "|";  // in no key name, "," is one
            c.with_check([](const re::launcher::Model&, const std::string& v) {
                std::istringstream words(v);
                for (std::string word; words >> word;)
                    if (!key_code(word)) return "No key is called \"" + word + "\".";
                return std::string();
            });
        }
    }
    model.add("controls", Kind::Message, "keys_note", "")
        .with_default(
            "Kept in the save folder, shared with the controls page of the game. A gamepad has fixed buttons.");

    // For this start, or for videos: developer things.
    model.add_page("workshop", "Workshop", true);
    const char* const once = "For one start";
    stored("workshop", Kind::Check, "cheats", "Cheats: teleporter for testers", "display")
        .with_help("The F10 menu gets a tab that starts a race on any track.")
        .disabled_when(
            [](const re::launcher::Model& m) { return m.checked("original") ? "Original mode has no cheats." : ""; });
    model.add("workshop", Kind::Check, "autopilot", "Autopilot")
        .in_group(once)
        .with_help("The computer drives your car.")
        .as_flag({"-autopilot"});
#ifdef _WIN32  // the Mac program records no videos (app/main_sdl.cpp)
    Control& record = model.add("workshop", Kind::Path, "record", "Record a video");
    record.in_group("Video").with_help("Of a whole play-through, .mp4.").as_switch("-record");
    record.path_kind = PathKind::SaveFile;
    record.filter = "Video|*.mp4";
    model.add("workshop", Kind::Number, "laps", "Laps")
        .in_group("Video")
        .with_help("Empty or 0: as set in the game.")
        .with_range(0, 999)
        .stored("game", "launcher", "laps")
        .as_switch("-laps")
        .disabled_when(needs_video);
    model.find("laps")->whole = true;
    model.add("workshop", Kind::Check, "cup", "A whole cup")
        .in_group("Video")
        .stored("game", "launcher", "cup")
        .as_flag({"-cup"})
        .disabled_when(needs_video);
    model.add("workshop", Kind::Check, "record_music", "Music in the video")
        .in_group("Video")
        .stored("game", "launcher", "record_music")
        .as_flag({"-record-music"})
        .disabled_when(needs_video);
#endif
    model.add("workshop", Kind::Text, "seed", "Seed")
        .in_group(once)
        .with_help("Of the random numbers, up to 8 hex digits.")
        .stored("game", "launcher", "seed")
        .as_switch("-seed")
        .with_check([](const re::launcher::Model&, const std::string& v) {
            const std::string digits = v.size() > 2 && v[0] == '0' && (v[1] == 'x' || v[1] == 'X') ? v.substr(2) : v;
            return digits.size() <= 8 && digits.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos
                       ? std::string()
                       : "Seed: up to 8 hexadecimal digits.";
        });
    Control& shot = model.add("workshop", Kind::Path, "shot", "Screenshot of the menu");
    shot.in_group("Screenshot").with_help("A .bmp file.").as_switch("-shot");
    shot.path_kind = PathKind::SaveFile;
    shot.filter = "Picture|*.bmp";
    model.add("workshop", Kind::Check, "quit", "Close after the screenshot")
        .in_group("Screenshot")
        .as_flag({"-quit"})
        .disabled_when(
            [](const re::launcher::Model& m) { return m.value("shot").empty() ? "Needs a screenshot file." : ""; });
    model.add("workshop", Kind::Check, "background", "Run in the background")
        .in_group(once)
        .with_help("No window in front. Only for a video, or a screenshot that closes.")
        .as_flag({"-background"})
        .disabled_when([](const re::launcher::Model& m) {
            const bool ends = !m.value("record").empty() || (!m.value("shot").empty() && m.checked("quit"));
            return ends ? "" : "A hidden game would never end.";
        });
    model.add("workshop", Kind::Message, "note", "")
        .with_default(
            "Videos, screenshots and background runs read no settings: Picture and Sound do not apply to them.");
}

FolderState Launcher::check_folder(const std::string& folder) {
    // An empty field means the folder of the launcher, the working directory of the game.
    const std::string& where = folder.empty() ? dir() : folder;
    if (!missing_file(where, {"Data/main.rbx"}).empty())
        return {false, Severity::Error, tr("No game data here: the folder must hold Data\\main.rbx.")};
    return re::launcher::Launcher::check_folder(where);
}

bool Launcher::ini_allowed(size_t index) const {
    // The ini files after the first are control<n>.ini: anvil neither reads nor writes them.
    return index == 0 && re::launcher::Launcher::ini_allowed(index);
}

bool Launcher::key_folders(std::string* game, std::string* save) const {
    // The game runs in the folder of the launcher and saves to the folder "save" there unless one is chosen.
    const std::string chosen = model.value("save_dir");
    return to_ansi(join_path(dir(), folder()), game) &&
           to_ansi(join_path(dir(), chosen.empty() ? "save" : chosen), save);
}

void Launcher::loaded() {
    // "Defaults": the keys of the game's own files.
    std::string game, save;
    if (!key_folders(&game, &save)) return;
    for (int player = 1; player <= kPlayers; ++player) {
        const KeyBindings keys = load_key_bindings_file(game + "/" + control_ini(player) + ".ini");
        for (const Action& action : kActions)
            model.find(control_id(player, action))->initial = binding_text(keys.*action.keys);
    }
}

void Launcher::changed(const std::string& id) {
    if (id == "save_dir") return reload();
    // As the game (BindingCapture::Finish, 0x429ff0): the key leaves every other control of both players.
    const Control* bound = model.find(id);
    if (!bound || bound->kind != Kind::Keys || bound->value.empty()) return;
    for (Control& c : model.controls())
        if (c.kind == Kind::Keys && c.id != id && iequals(c.value, bound->value)) c.value.clear();
}

bool Launcher::save() {
    std::vector<std::pair<Control*, std::string>> before;  // what was loaded, of the players to write
    std::vector<int> players;
    for (int player = 1; player <= kPlayers; ++player) {
        bool dirty = false;
        for (const Action& action : kActions) dirty = model.find(control_id(player, action))->changed() || dirty;
        if (!dirty) continue;
        players.push_back(player);
        for (const Action& action : kActions) {
            Control* c = model.find(control_id(player, action));
            before.emplace_back(c, c->loaded);
        }
    }
    if (!re::launcher::Launcher::save()) return false;
    if (players.empty() || !own_files()) return true;
    std::string game, save;
    bool written = key_folders(&game, &save);
    for (const int player : players) {
        KeyBindings keys;
        for (const Action& action : kActions) keys.*action.keys = parse_keys(model.value(control_id(player, action)));
        written = written && save_player_keys(game, save, player, keys);
    }
    if (written) return true;
    for (const auto& [control, loaded] : before) control->loaded = loaded;  // still to be saved
    const std::string text = tr("The keys could not be written to the save folder.");
    re::log_line("%s", text.c_str());
    view().message(Severity::Error, text);
    return false;
}

std::optional<std::string> Launcher::read_value(const Control& control, const IniFile& ini, const IniRef& ref) {
    for (int player = 1; player <= kPlayers; ++player) {
        if (ref.ini != control_ini(player)) continue;
        // As the engine reads them: the file of the save folder, else the game's own.
        std::string game, save;
        if (!own_files() || !key_folders(&game, &save)) return std::nullopt;
        const KeyBindings keys = load_player_keys(game, save, player);
        for (const Action& action : kActions)
            if (ref.key == action.key) return binding_text(keys.*action.keys);
    }
    std::optional<std::string> raw = ini.get(ref.section, ref.key);
    if (!raw) return std::nullopt;
    raw = utf8_from_system_ansi(*raw);
    if (ref.section == "launcher") {  // hand-edited nonsense in laps or seed: start from the default
        Control probe = control;
        probe.value = *raw;
        return model.problem(probe).empty() ? raw : std::nullopt;
    }
    // [display] and [sound] as the engine reads them: its spellings, and the default for what it would not take.
    return setting(parse_settings(ini.text()), ref.section, ref.key);
}

bool Launcher::write_value(const Control& control, IniFile& ini, const std::string& ini_id) {
    // The folder of the launcher is stored as empty, so that a folder with game and launcher can be moved.
    if (control.id != "game_dir" || !iequals(control.value, dir()))
        return re::launcher::Launcher::write_value(control, ini, ini_id);
    Control here = control;
    here.value.clear();
    return re::launcher::Launcher::write_value(here, ini, ini_id);
}

std::vector<std::string> Launcher::arguments() {
    std::vector<std::string> args = re::launcher::Launcher::arguments();
    args.insert(args.begin(), "-menu");
    // An unattended run (-play -background): the menus come up once and end, nobody is there to close them.
    for (const char* name : {"-quit", "-background"})
        if (background() && std::find(args.begin(), args.end(), name) == args.end()) args.emplace_back(name);
    return args;
}

void Launcher::pressed(const std::string& id, Progress& progress) {
    if (id != "music_cd") return;
    // On a worker thread: read the model first, leave the result for finished().
    std::string game, cue;
    if (!to_ansi(folder().empty() ? dir() : folder(), &game) || !to_ansi(model.value("music_cue"), &cue)) {
        report_ = tr("The music was not copied: the game cannot read this path.");
        return;
    }
    progress.report(0, tr("Looking for the music..."));
    const auto each = [this, &progress](int track, double done) {
        progress.report(done, tr("Copying track %1", {std::to_string(track)}));
        return !progress.cancelled();
    };
    CdDriveImport done;
    if (cue.empty())
        done = import_cd_drive(game, each);
    else
        static_cast<audio::CdImport&>(done) = audio::import_cue(cue, game, each);
    if (cue.empty() && !done.drive)
        report_ = tr("No music CD in a drive. Choose the .cue of a CD image above and copy again.");
    else if (!done.error.empty())
        report_ = tr("The music was not copied: %1.", {from_ansi(done.error)});
    else
        report_ =
            tr("Music copied: %1 new, %2 already there.", {std::to_string(done.written), std::to_string(done.kept)});
    re::log_line("%s", report_.c_str());
    progress.report(1, report_);
}

void Launcher::finished(const std::string& id) {
    if (id != "music_cd") return;
    model.find("music_report")->value = report_;
    view().refresh();
}

}  // namespace funk::launcher
