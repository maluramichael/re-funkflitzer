#include "data/controls.h"
#include "re/ci_path.h"
#include "re/log.h"

#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string_view>
#include <utility>

namespace funk {

namespace {

// g_keyNames (0x0046da34): the name of every virtual key code that can be bound
constexpr std::array<const char*, 256> kKeyNames = [] {
    std::array<const char*, 256> n{};
    n[0x08] = "Backspace";
    n[0x09] = "Tab";
    n[0x0c] = "Clear";
    n[0x0d] = "Enter";
    n[0x10] = "Shift";
    n[0x11] = "Control";
    n[0x13] = "Pause";
    n[0x14] = "CapsLock";
    n[0x1b] = "Escape";
    n[0x20] = "Space";
    n[0x21] = "PgUp";
    n[0x22] = "PgDn";
    n[0x23] = "End";
    n[0x24] = "Home";
    n[0x25] = "Left";
    n[0x26] = "Up";
    n[0x27] = "Right";
    n[0x28] = "Down";
    n[0x2d] = "Insert";
    n[0x2e] = "Delete";
    constexpr const char* digits[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
    for (int i = 0; i < 10; i++) n[static_cast<std::size_t>(0x30 + i)] = digits[i];
    constexpr const char* letters[] = {"A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
                                       "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z"};
    for (int i = 0; i < 26; i++) n[static_cast<std::size_t>(0x41 + i)] = letters[i];
    n[0x6a] = "Numpad*";
    n[0x6b] = "Numpad+";
    n[0x6c] = "Separator";
    n[0x6d] = "Numpad-";
    n[0x6f] = "Numpad/";
    constexpr const char* functions[] = {"F1",  "F2",  "F3",  "F4",  "F5",  "F6",  "F7",  "F8",
                                         "F9",  "F10", "F11", "F12", "F13", "F14", "F15", "F16",
                                         "F17", "F18", "F19", "F20", "F21", "F22", "F23", "F24"};
    for (int i = 0; i < 24; i++) n[static_cast<std::size_t>(0x70 + i)] = functions[i];
    n[0x90] = "NumLock";
    n[0x91] = "Scroll";
    n[0xba] = ";";
    n[0xbb] = "=";
    n[0xbc] = ",";
    n[0xbd] = "-";
    n[0xbe] = ".";
    n[0xbf] = "/";
    n[0xc0] = "`";
    n[0xdb] = "[";
    n[0xdc] = "\\";
    n[0xdd] = "]";
    n[0xde] = "'";
    return n;
}();

bool equal_ignoring_case(const std::string& a, const char* b) {
    std::size_t i = 0;
    for (; i < a.size() && b[i]; i++) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return i == a.size() && !b[i];
}

// the German words of g_germanWords (0x0046ac0c) where they differ from the English ones, Latin-1
constexpr std::pair<const char*, const char*> kGermanWords[] = {
    {"Backspace",
     "R\xfc"
     "ckw\xe4"
     "rts-l\xf6"
     "schen"},
    {"Tab", "Tabulatortaste"},
    {"Enter", "Eingabetaste"},
    {"Control", "Strg"},
    {"CapsLock", "Feststelltaste"},
    {"Escape", "Escape-Taste"},
    {"Space", "Leertaste"},
    {"PgUp",
     "Bild-aufw\xe4"
     "rts"},
    {"PgDn",
     "Bild-abw\xe4"
     "rts"},
    {"End", "Ende"},
    {"Home", "Pos1-Taste"},
    {"Left", "Links"},
    {"Up",
     "Aufw\xe4"
     "rts"},
    {"Right", "Rechts"},
    {"Down",
     "Abw\xe4"
     "rts"},
    {"Insert", "Einfg"},
    {"Delete", "Entf"},
    {"Numpad*", "Ziffernblock *"},
    {"Numpad+", "Ziffernblock +"},
    {"Numpad-", "Ziffernblock -"},
    {"Numpad/", "Ziffernblock /"},
    {"Scroll", "Rollen"},
};

std::vector<std::uint8_t> read_file(const std::string& path) {
    std::ifstream in(re::ci_path(path), std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

bool read_ini(const std::string& path, IniFile& ini) {
    const std::vector<std::uint8_t> bytes = read_file(path);
    std::string error;
    return !bytes.empty() && ini.parse(Blob{bytes.data(), bytes.size()}, error);
}

std::string control_file(const std::string& dir, int player) {
    return dir + "/control" + std::to_string(player) + ".ini";
}

// g_hatNames (0x0046da20)
constexpr std::array<const char*, 5> kHatNames{"center", "up", "right", "down", "left"};
constexpr std::string_view kAxisLetters = "xyzruv";

struct KeyboardControl {
    const char* name;
    std::vector<int> KeyBindings::* keys;
};
// the controls the engine drives by
constexpr KeyboardControl kKeyboardView[] = {{"Accelerate", &KeyBindings::accelerate},
                                             {"Brake", &KeyBindings::brake},
                                             {"TurnLeft", &KeyBindings::turn_left},
                                             {"TurnRight", &KeyBindings::turn_right},
                                             {"Fire", &KeyBindings::fire}};

constexpr bool named(DriveControl control, std::string_view name) {
    return kControlNames[static_cast<std::size_t>(control)] == name;
}
static_assert(named(DriveControl::kAccelerate, "Accelerate") && named(DriveControl::kBrake, "Brake") &&
              named(DriveControl::kTurnLeft, "TurnLeft") && named(DriveControl::kTurnRight, "TurnRight") &&
              named(DriveControl::kFire, "Fire"));

std::size_t control_index(const std::string& name) {
    std::size_t i = 0;
    while (i < kControlNames.size() && name != kControlNames[i]) i++;
    return i;  // only called with names of the table
}

bool starts_ignoring_case(const std::string& word, const char* start) {
    return equal_ignoring_case(word.substr(0, std::string(start).size()), start);
}

// the file a player's controls come from: the one of the save folder, else the game's own
std::string player_file(const std::string& game_dir, const std::string& save_dir, int player) {
    if (!save_dir.empty() && !read_file(control_file(save_dir, player)).empty()) return control_file(save_dir, player);
    return control_file(game_dir, player);
}

}  // namespace

std::string binding_name(const Binding& binding) {
    switch (binding.type) {
        case Binding::Type::kButton:
            return "button" + std::to_string(binding.code + 1);
        case Binding::Type::kAxis:
            return std::string(1, kAxisLetters[static_cast<std::size_t>(binding.code)]) + "axis" +
                   (binding.direction > 0 ? '+' : '-');
        case Binding::Type::kHat:
            return std::string("hat-") + kHatNames[static_cast<std::size_t>(binding.code)];
        default:
            return key_name(binding.code);
    }
}

std::optional<Binding> parse_binding(int device, const std::string& word) {
    using Type = Binding::Type;
    if (device == 0) {
        const int key = key_code(word);
        return key ? std::optional<Binding>{{Type::kKey, key, 1}} : std::nullopt;
    }
    if (starts_ignoring_case(word, "button")) {
        // as the original only the first digit counts
        if (word.size() > 6 && word[6] >= '1' && word[6] <= '8') return Binding{Type::kButton, word[6] - '1', 1};
    } else if (starts_ignoring_case(word, "hat-")) {
        for (std::size_t i = 0; i < kHatNames.size(); i++) {
            if (equal_ignoring_case(word.substr(4), kHatNames[i]))
                return Binding{Type::kHat, static_cast<int>(i), i ? 1 : 0};
        }
    } else if (word.size() > 5 && equal_ignoring_case(word.substr(1, 4), "axis") &&
               (word[5] == '+' || word[5] == '-')) {
        const std::size_t axis = kAxisLetters.find(word[0]);
        if (axis != std::string_view::npos)
            return Binding{Type::kAxis, static_cast<int>(axis), word[5] == '+' ? 1 : -1};
    }
    return std::nullopt;
}

std::string binding_text(int device, const std::string& words) {
    std::istringstream in(words);
    std::string text;
    for (std::string word; in >> word;) {
        const std::optional<Binding> binding = parse_binding(device, word);
        if (!binding) continue;
        if (!text.empty()) text += ' ';
        text += binding_name(*binding);
    }
    return text;
}

void release_elsewhere(std::array<ControlBindings, 2>& players, std::size_t player, DriveControl control) {
    constexpr std::size_t kSharedControls = 19;  // Accelerate to CameraModeDec
    const int device = players[player].device;
    const std::string text = binding_text(device, players[player].active_words(control));
    if (text.empty()) return;
    for (std::size_t p = 0; p < players.size(); p++) {
        for (std::size_t c = 0; c < kSharedControls; c++) {
            if (p == player && c == static_cast<std::size_t>(control)) continue;
            std::string& other = players[p].words[static_cast<std::size_t>(device)][c];
            if (binding_text(device, other) == text) other.clear();
        }
    }
}

void use_present_device(ControlBindings& bindings, const std::function<bool(int)>& joystick_present) {
    if (bindings.device < kFirstJoystick) return;
    if (!joystick_present || !joystick_present(bindings.device - kFirstJoystick)) bindings.device = kKeyboardDevice;
}

ControlBindings load_control_bindings(const IniFile& ini) {
    ControlBindings b;
    // ControlMap::Load: the device is 0 (the keyboard) unless a section says active=true, the last one wins
    for (std::size_t d = 0; d < kDeviceNames.size(); d++) {
        if (equal_ignoring_case(ini.get_string(kDeviceNames[d], "active", ""), "true")) b.device = static_cast<int>(d);
        for (std::size_t i = 0; i < kControlNames.size(); i++)
            b.words[d][i] = ini.get_string(kDeviceNames[d], kControlNames[i], "");
    }
    return b;
}

ControlBindings default_control_bindings(int player, bool game_pad) {
    ControlBindings b;
    const auto set = [&b](int device, const char* control, const char* words) {
        b.words[static_cast<std::size_t>(device)][control_index(control)] = words;
    };
    for (const int device : {1, 2}) {  // the mouse and the first joystick
        set(device, "Accelerate", "yaxis-");
        set(device, "Brake", "yaxis+");
        set(device, "TurnLeft", "xaxis-");
        set(device, "TurnRight", "xaxis+");
        set(device, "Fire", "button1");
    }
    if (game_pad) {
        set(2, "Accelerate", "button1");
        set(2, "Brake", "button2");
        set(2, "Fire", "button8");
    }
    constexpr const char* kKeys[3][5] = {
        {"Up", "Down", "Left", "Right", "Space"}, {"W", "Y", "A", "D", "F"}, {"I", "K", "J", "L", "P"}};
    if (player >= 1 && player <= 3) {
        for (std::size_t i = 0; i < 5; i++) set(0, kKeyboardView[i].name, kKeys[player - 1][i]);
    }
    if (player >= 1 && player <= 4) {
        const std::string number = std::to_string(player);
        set(0, "Trick1", number.c_str());
        set(0, "Trick2", ("Control " + number).c_str());
    }
    return b;
}

bool save_control_bindings(const std::string& save_dir, int player, const ControlBindings& bindings) {
    if (save_dir.empty()) return false;
    std::error_code ignored;
    std::filesystem::create_directories(save_dir, ignored);
    std::ofstream out(control_file(save_dir, player), std::ios::binary);
    for (std::size_t d = 0; d < kDeviceNames.size(); d++) {
        out << '[' << kDeviceNames[d] << "]\r\nactive=" << (bindings.device == static_cast<int>(d) ? "true" : "false")
            << "\r\n";
        for (std::size_t i = 0; i < kControlNames.size(); i++) {
            if (!bindings.words[d][i].empty()) out << kControlNames[i] << '=' << bindings.words[d][i] << "\r\n";
        }
    }
    out.close();
    return !out.fail();
}

std::string key_name(int code) {
    return code > 0 && code < 256 && kKeyNames[static_cast<std::size_t>(code)]
               ? kKeyNames[static_cast<std::size_t>(code)]
               : "";
}

bool reserved_key(int code) {
    return (code >= 0x70 && code <= 0x7e) || code == 0x1b || code == 0x13;
}

std::vector<int> parse_keys(const std::string& value) {
    std::vector<int> keys;
    std::istringstream words(value);
    std::string word;
    while (words >> word) {
        if (const int code = key_code(word)) keys.push_back(code);
    }
    return keys;
}

std::string binding_text(const std::vector<int>& keys) {
    std::string text;
    for (const int key : keys) {
        const std::string name = key_name(key);
        if (name.empty()) continue;
        if (!text.empty()) text += ' ';
        text += name;
    }
    return text;
}

std::string german_binding_text(const std::string& text) {
    if (const std::size_t button = text.find("button"); button != std::string::npos) return text.substr(button);
    if (const std::size_t axis = text.find("axis"); axis != std::string::npos) return text.substr(0, axis + 4);
    std::istringstream words(text);
    std::string word, out;
    while (words >> word) {
        for (const auto& [english, german] : kGermanWords) {
            if (equal_ignoring_case(word, english)) {
                word = german;
                break;
            }
        }
        if (!out.empty()) out += ' ';
        out += word;
    }
    return out;
}

int key_code(const std::string& name) {
    for (std::size_t key = 0; key < kKeyNames.size(); key++) {
        if (kKeyNames[key] && equal_ignoring_case(name, kKeyNames[key])) return static_cast<int>(key);
    }
    return 0;
}

bool KeyBindings::down(const std::vector<int>& keys, const std::function<bool(int)>& key_down) {
    if (keys.empty()) return false;
    for (const int key : keys) {
        if (!key_down(key)) return false;
    }
    return true;
}

KeyBindings load_key_bindings(const IniFile& ini) {
    const ControlBindings all = load_control_bindings(ini);
    KeyBindings b;
    for (const KeyboardControl& control : kKeyboardView)
        b.*control.keys = parse_keys(all.words[0][control_index(control.name)]);
    return b;
}

KeyBindings load_key_bindings_file(const std::string& path) {
    IniFile ini;
    return read_ini(path, ini) ? load_key_bindings(ini) : KeyBindings{};
}

std::vector<int> load_pause_keys(const std::string& game_dir) {
    IniFile ini;
    std::vector<int> keys;
    if (read_ini(game_dir + "/game.ini", ini)) keys = parse_keys(ini.get_string("Keyboard", "PauseGame", ""));
    return keys.empty() ? std::vector<int>{'P'} : keys;
}

KeyBindings load_player_keys(const std::string& game_dir, const std::string& save_dir, int player) {
    return load_key_bindings_file(player_file(game_dir, save_dir, player));
}

ControlBindings load_player_controls(const std::string& game_dir, const std::string& save_dir, int player) {
    IniFile ini;
    if (read_ini(player_file(game_dir, save_dir, player), ini)) return load_control_bindings(ini);
    // not every edition has the control files: the keys of the original's defaults
    re::log_line("control%d.ini not found, left out: default keys", player);
    return default_control_bindings(player);
}

void set_keys(ControlBindings& bindings, const KeyBindings& keys) {
    bool any = false;
    for (const KeyboardControl& control : kKeyboardView) any = any || !(keys.*control.keys).empty();
    // no keys at all: the player drives with the other device, that must not clear [Keyboard]
    if (!any && bindings.device != 0) return;
    bindings.device = 0;
    for (const KeyboardControl& control : kKeyboardView) {
        std::string& words = bindings.words[0][control_index(control.name)];
        // the same keys keep the text of the file, with the words the engine does not know
        if (parse_keys(words) != keys.*control.keys) words = binding_text(keys.*control.keys);
    }
}

bool save_player_keys(const std::string& game_dir, const std::string& save_dir, int player, const KeyBindings& keys) {
    ControlBindings all = load_player_controls(game_dir, save_dir, player);
    set_keys(all, keys);
    return save_control_bindings(save_dir, player, all);
}

}  // namespace funk
