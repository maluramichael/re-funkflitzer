#pragma once
// control<n>.ini: the game controls of one player (VehicleControls::Load 0x00421630, ControlMap::Load 0x0044fff0 and
// Save 0x00450170). One section per device, each with the binding words of every control; the engine drives by
// the active one, the rest is kept for a save. KeyBindings is the keyboard as the launcher changes it. Several words
// ("Control 1") are a chord.
#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "data/inifile.h"

namespace funk {

// g_deviceNames (0x0046da18): the sections of the file, the index is the device number
inline constexpr std::array<const char*, 6> kDeviceNames{"Keyboard",  "Mouse",     "Joystick1",
                                                         "Joystick2", "Joystick3", "Joystick4"};
inline constexpr int kKeyboardDevice = 0;
inline constexpr int kMouseDevice = 1;
inline constexpr int kFirstJoystick = 2;  // Joystick1, the others follow

// g_controlInfo (0x0046dfa0) without NoAction, in the order Save writes them
inline constexpr std::array<const char*, 35> kControlNames{"Accelerate",
                                                           "Brake",
                                                           "TurnLeft",
                                                           "TurnRight",
                                                           "EdgeBoost",
                                                           "TurnBoost",
                                                           "PreJump",
                                                           "Jump",
                                                           "Fire",
                                                           "Trick1",
                                                           "Trick2",
                                                           "Trick3",
                                                           "Trick4",
                                                           "Trick5",
                                                           "Trick6",
                                                           "Trick7",
                                                           "Trick8",
                                                           "CameraModeInc",
                                                           "CameraModeDec",
                                                           "CameraOrbitLeft",
                                                           "CameraOrbitRight",
                                                           "CameraCloser",
                                                           "CameraAway",
                                                           "CameraRaise",
                                                           "CameraLower",
                                                           "CameraZoomIn",
                                                           "CameraZoomOut",
                                                           "WirePrevObject",
                                                           "WireNextObject",
                                                           "WireFlaggedObjects",
                                                           "WireTransponders",
                                                           "WireAllObjects",
                                                           "ReloadINIConfigs",
                                                           "SavePointText",
                                                           "PauseGame"};

// the controls the engine drives by, index into kControlNames
enum class DriveControl { kAccelerate = 0, kBrake = 1, kTurnLeft = 2, kTurnRight = 3, kFire = 8 };

// What the tuning page sets per axis control (ControlInfo::m_deadZone and m_saturation, g_controlInfo 0x0046dfa0), in
// percent.
struct AxisTuning {
    int dead_spot = 10;  // nothing below it
    int range = 100;     // the deflection that counts as full
};
// Accelerate, Brake, TurnLeft and TurnRight. The page shows one slider for both turns and gives both the value.
using Tuning = std::array<AxisTuning, 4>;
// the controls of the tuning that LoadSettings (0x42e830) and SaveSettings (0x42ebf0) keep: g_tunedControls is {1, 2,
// 3} without TurnRight, which therefore starts every program at 10 and 100
inline constexpr std::size_t kSavedTuning = 3;

struct ControlBindings {
    int device = 0;  // the active one, index into kDeviceNames
    // per device and control (index into kControlNames) the words as the file has them, also unknown ones
    std::array<std::array<std::string, kControlNames.size()>, kDeviceNames.size()> words;

    // the words of a control for the active device
    std::string& active_words(DriveControl control) {
        return words[static_cast<std::size_t>(device)][static_cast<std::size_t>(control)];
    }
    const std::string& active_words(DriveControl control) const {
        return words[static_cast<std::size_t>(device)][static_cast<std::size_t>(control)];
    }
};

// One binding word of a device (Binding::Parse, 0x0044ce10).
struct Binding {
    enum class Type { kKey, kButton, kAxis, kHat };
    Type type = Type::kKey;
    int code = 0;       // virtual key, button 0 to 7, axis 0 to 5 (xyzruv) or hat center, up, right, down, left
    int direction = 1;  // of an axis: -1 or 1
};
std::optional<Binding> parse_binding(int device, const std::string& word);
// ControlMap::GetBindingText (0x0044ff30): the words of `words` the device knows, as the original spells them.
std::string binding_text(int device, const std::string& words);
// The end of BindingCapture::Finish (0x00429ff0): what the active device of `player` (0 or 1) has on `control` leaves
// every other driving and trick control of both players.
void release_elsewhere(std::array<ControlBindings, 2>& players, std::size_t player, DriveControl control);
// SelectBindingPlayer (0x0042abb0): a device that is not there gives way to the keyboard. `joystick_present` answers
// for Joystick1 (0) to Joystick4; none: there is no joystick.
void use_present_device(ControlBindings& bindings, const std::function<bool(int)>& joystick_present);
// Binding::GetName (gameinput.cpp): "button1", "xaxis+", "hat-up" or the name of a key
std::string binding_name(const Binding& binding);

// The active device (the last section with active=true wins) and the words of all sections.
ControlBindings load_control_bindings(const IniFile& ini);
// Vehicles::SetDefaultControls (0x004216b0) for player 1 to 4. `game_pad`: the joystick drives by buttons 1 and 2
// and fires with button 8.
ControlBindings default_control_bindings(int player, bool game_pad = false);
// ControlMap::Save: all sections into control<n>.ini of the save folder. false without a save folder or on a write
// error.
bool save_control_bindings(const std::string& save_dir, int player, const ControlBindings& bindings);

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
// The names of the keys of a control, "Control 1" for a chord, empty if it is not bound.
std::string binding_text(const std::vector<int>& keys);
// TranslateText (0x42b1c0): the words of a binding text in German ("Strg 1", "Leertaste"), Latin-1. As in the original
// an axis loses its sign ("yaxis" for "yaxis-") unless a button comes before it.
std::string german_binding_text(const std::string& text);

// The bindings of [Keyboard], also if another device is the active one.
KeyBindings load_key_bindings(const IniFile& ini);
// The same from a file; no keys if it cannot be read.
KeyBindings load_key_bindings_file(const std::string& path);
// The keys of player 1 or 2: control<n>.ini of the save folder (what the controls page saved), else of the game.
KeyBindings load_player_keys(const std::string& game_dir, const std::string& save_dir, int player);
// All sections of the same file; the defaults if it cannot be read.
ControlBindings load_player_controls(const std::string& game_dir, const std::string& save_dir, int player);
// Takes over the keys of the five controls. Keys make the keyboard the active device; without any key the device stays.
void set_keys(ControlBindings& bindings, const KeyBindings& keys);
// The keys of PauseGame in game.ini of the game folder ([Keyboard], loaded by Race::Start 0x00413800). P, as in the
// file of the game, if it cannot be read or does not bind the control.
std::vector<int> load_pause_keys(const std::string& game_dir);
// The five controls of [Keyboard] into control<n>.ini of the save folder, everything else as the file of the save
// folder has it, else the game's own (which stays as it is), else the defaults (set_keys). false without a save folder
// or on a write error.
bool save_player_keys(const std::string& game_dir, const std::string& save_dir, int player, const KeyBindings& keys);

}  // namespace funk
