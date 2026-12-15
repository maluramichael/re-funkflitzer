#include "data/controls.h"

#include <array>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <sstream>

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

std::vector<int> parse_keys(const std::string& value) {
    std::vector<int> keys;
    std::istringstream words(value);
    std::string word;
    while (words >> word) {
        if (const int code = key_code(word)) keys.push_back(code);
    }
    return keys;
}

}  // namespace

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
    std::ifstream in(path, std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    IniFile ini;
    std::string error;
    if (bytes.empty() || !ini.parse(Blob{bytes.data(), bytes.size()}, error)) return {};
    return load_key_bindings(ini);
}

}  // namespace funk
