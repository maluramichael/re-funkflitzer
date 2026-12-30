#include "data/controls.h"
#include "re/ci_path.h"

#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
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

}  // namespace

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
    KeyBindings b;
    // ControlMap::Load: the device is 0 (the keyboard) unless a section says active=true, the last one wins
    int device = 0;
    constexpr const char* kDevices[] = {"Keyboard", "Mouse", "Joystick1", "Joystick2", "Joystick3", "Joystick4"};
    for (int i = 0; i < 6; i++) {
        if (equal_ignoring_case(ini.get_string(kDevices[i], "active", ""), "true")) device = i;
    }
    if (device != 0) return b;
    b.accelerate = parse_keys(ini.get_string("Keyboard", "Accelerate", ""));
    b.brake = parse_keys(ini.get_string("Keyboard", "Brake", ""));
    b.turn_left = parse_keys(ini.get_string("Keyboard", "TurnLeft", ""));
    b.turn_right = parse_keys(ini.get_string("Keyboard", "TurnRight", ""));
    b.fire = parse_keys(ini.get_string("Keyboard", "Fire", ""));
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
    if (!save_dir.empty() && !read_file(control_file(save_dir, player)).empty())
        return load_key_bindings_file(control_file(save_dir, player));
    return load_key_bindings_file(control_file(game_dir, player));
}

bool save_player_keys(const std::string& save_dir, int player, const KeyBindings& keys) {
    if (save_dir.empty()) return false;
    std::error_code ignored;
    std::filesystem::create_directories(save_dir, ignored);
    std::ofstream out(control_file(save_dir, player), std::ios::binary);
    out << "[Keyboard]\r\nactive=true\r\n";
    out << "Accelerate=" << binding_text(keys.accelerate) << "\r\n";
    out << "Brake=" << binding_text(keys.brake) << "\r\n";
    out << "TurnLeft=" << binding_text(keys.turn_left) << "\r\n";
    out << "TurnRight=" << binding_text(keys.turn_right) << "\r\n";
    out << "Fire=" << binding_text(keys.fire) << "\r\n";
    return static_cast<bool>(out);
}

}  // namespace funk
