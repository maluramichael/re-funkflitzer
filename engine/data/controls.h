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

// The bindings of [Keyboard]; nothing if another device is the active one (a section with active=true), as
// ControlMap::Load chooses m_device: the keyboard unless a section says otherwise.
KeyBindings load_key_bindings(const IniFile& ini);
// The same from a file; no keys if it cannot be read.
KeyBindings load_key_bindings_file(const std::string& path);

}  // namespace funk
