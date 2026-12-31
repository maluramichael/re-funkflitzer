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
#include "re/launcher/standard.h"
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
    // The menu key is one of the function keys, which no control of a player takes.
    const bool menu_key = focused().rfind("c:menu_key", 0) == 0;
    return reserved_key(input.code) && !menu_key ? std::string() : funk::key_name(input.code);
}

Info info() {
    Info out{kAppId, "Funk-Flitzer", FUNKFLITZER_VERSION, "FUNKFLITZER", {"funkflitzer"}, true};
    out.log_file = data_folder(re::launcher::executable_dir()).log;
    return out;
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
    ini.beside_only = true;  // no fallback: ini_path() already is the one place the engine reads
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
    re::launcher::add_skip_intro(model, "game", "display", defaults.skip_intro)
        .disabled_when(
            [](const re::launcher::Model& m) { return m.checked("original") ? "Original mode plays the films." : ""; });
    stored("game", Kind::Check, "original", "Original mode", "display")
        .with_help("The intro films, no gamepad, nothing the engine adds.");
    model.add("game", Kind::Path, "save_dir", "Save folder")
        .with_help(
            "Players and keys. Empty: the folder save next to the game program, or in your user folder if that one "
            "cannot be written.")
        .stored("game", "launcher", "save")
        .as_switch("-save");

    re::launcher::add_cheats(model, "game", "display", defaults.cheats)
        .with_help("The F10 menu gets a tab that starts a race on any track.")
        .disabled_when(
            [](const re::launcher::Model& m) { return m.checked("original") ? "Original mode has no cheats." : ""; });

    model.add_page("picture", "Picture");
    re::launcher::add_window_mode(model, "game", "display", false, to_string(defaults.display.mode));
    Control& size =
        re::launcher::add_window_size(model, "game", "display", defaults.display.width, defaults.display.height);
    size.with_choices(window_sizes())
        .disabled_when([](const re::launcher::Model& m) {
            return m.value("window") == "borderless" ? "Borderless fills the screen." : "";
        })
        .with_check([](const re::launcher::Model&, const std::string& v) {
            int w = 0, h = 0;
            return parse_size(v, &w, &h) && w >= 320 && h >= 320 ? std::string()
                                                                 : "Window size: width x height, each from 320.";
        });
    Control& renderer = re::launcher::add_renderer(model, "game", "display", {"auto", "d3d9", "gdi"});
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
    re::launcher::add_borders(model, "game", "display", defaults.display.blur_borders ? "blur" : "black");
    re::launcher::add_vsync(model, "game", "display", defaults.display.vsync);
    re::launcher::add_performance_display(model, "picture", "game", "display");

    model.add_page("sound", "Sound");
    using re::settings::Volume;
    const auto volume = [this](Volume channel, int initial) -> Control& {
        return re::launcher::add_volume(model, "game", "sound", channel, initial).in_group("Volumes");
    };
    volume(Volume::Master, defaults.sound.master);
    Control& effects =
        volume(Volume::Sfx, defaults.sound.sound).with_help("In the menus. In a race they always play at full volume.");
    stored("sound", Kind::Slider, "engine_volume", "Engine sounds", "sound").with_range(0, 100, 5).in_group("Volumes");
    Control& voices = volume(Volume::Voice, defaults.sound.announcer);
    volume(Volume::Music, defaults.sound.music);
    for (const re::settings::OldKey& renamed : kRenamedKeys)
        (std::string(renamed.key) == effects.id ? effects : voices).formerly("sound", renamed.old_key);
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
    Control& menu_key = re::launcher::add_menu_key(model, "game", "display", defaults.menu_key);
    for (int i = 1; i <= 12; ++i) menu_key.key_names.push_back("F" + std::to_string(i));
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
}

FolderState Launcher::check_folder(const std::string& folder) {
    // An empty field means the folder of the launcher, the working directory of the game.
    const std::string& where = folder.empty() ? dir() : folder;
    if (!missing_file(where, {"Data/main.rbx"}).empty())
        return {false, Severity::Error, tr("No game data here: the folder must hold Data\\main.rbx.")};
    return re::launcher::Launcher::check_folder(where);
}

std::string Launcher::ini_path(const IniSpec& spec) const {
    return spec.id == "game" ? data_folder(dir()).ini : re::launcher::Launcher::ini_path(spec);
}

bool Launcher::ini_allowed(size_t index) const {
    // The ini files after the first are control<n>.ini: anvil neither reads nor writes them.
    return index == 0 && re::launcher::Launcher::ini_allowed(index);
}

bool Launcher::key_folders(std::string* game, std::string* save) const {
    // The game runs in the folder of the launcher and saves to save/ of the data folder unless one is chosen.
    const std::string chosen = model.value("save_dir");
    return to_ansi(join_path(dir(), folder()), game) &&
           to_ansi(chosen.empty() ? join_path(data_folder(dir()).dir, "save") : join_path(dir(), chosen), save);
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

std::optional<std::string> Launcher::read_value(const Control&, const IniFile& ini, const IniRef& ref) {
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
    if (ref.section == "launcher") return raw;
    // [display] and [sound] as the engine reads them: its spellings, and the default for what it would not take.
    std::string key = ref.key;
    for (const re::settings::OldKey& renamed : kRenamedKeys)
        if (key == renamed.old_key) key = renamed.key;
    return setting(parse_settings(ini.text()), ref.section, key);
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
