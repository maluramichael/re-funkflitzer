#pragma once
// control<n>.ini: the keys of the game controls of one player (VehicleControls::Load 0x00421630, ControlMap::Load and
// the key names of src/chaos/input/gameinput.cpp). Only the section [Keyboard] is read; mouse and joysticks are left
// out. A value of several names ("Control 1") is a chord: the control is down while all its keys are.
#include <functional>
#include <string>
#include <vector>

#include "data/inifile.h"

namespace funk {

// virtual key codes per control, empty = not bound
struct KeyBindings {
    std::vector<int> accelerate;
    std::vector<int> brake;
    std::vector<int> turn_left;
    std::vector<int> turn_right;
    std::vector<int> fire;

    // whether a control is down: all its keys are, by `key_down(virtual key code)`
    static bool down(const std::vector<int>& keys, const std::function<bool(int)>& key_down);
};

// The virtual key code of a key name of the original ("W", "Space", "Left"), 0 if there is none.
int key_code(const std::string& name);
// The name of a virtual key code as control<n>.ini has it, empty if the key cannot be bound.
std::string key_name(int code);
// g_reservedKeys (0x00463434): F1 to F15, Escape and Pause are never bound.
bool reserved_key(int code);
// The codes of the key names of a binding text ("Control 1"), unknown words are left out.
std::vector<int> parse_keys(const std::string& value);
// ControlMap::GetBindingText: the names of the keys of a control, "Control 1" for a chord, empty if it is not bound.
std::string binding_text(const std::vector<int>& keys);
// TranslateText (0x42b1c0): the words of a binding text in German ("Strg 1", "Leertaste"), Latin-1.
std::string german_binding_text(const std::string& text);

// The bindings of [Keyboard]; nothing if another device is the active one (a section with active=true), as
// ControlMap::Load chooses m_device: the keyboard unless a section says otherwise.
KeyBindings load_key_bindings(const IniFile& ini);
// The same from a file; no keys if it cannot be read.
KeyBindings load_key_bindings_file(const std::string& path);
// The keys of player 1 or 2: control<n>.ini of the save folder (what the controls page saved), else of the game.
KeyBindings load_player_keys(const std::string& game_dir, const std::string& save_dir, int player);
// The keys of PauseGame in game.ini of the game folder ([Keyboard], loaded by Race::Start 0x00413800). P, as in the
// file of the game, if it cannot be read or does not bind the control.
std::vector<int> load_pause_keys(const std::string& game_dir);
// VehicleControls::Save for the keyboard: [Keyboard] with active=true and the five controls into control<n>.ini of the
// save folder. The game's own file stays as it is. false without a save folder or on a write error.
bool save_player_keys(const std::string& save_dir, int player, const KeyBindings& keys);

}  // namespace funk
