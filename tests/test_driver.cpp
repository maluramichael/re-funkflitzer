// A human driver: the keys of control1.ini, the control messages of Vehicle::OnInput and a race that ends.
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "data/controls.h"
#include "flow/field.h"
#include "flow/prefs.h"
#include "flow/race_setup.h"
#include "re/test.h"
#include "re/vk.h"
#include "sim/driver_input.h"
#include "sim/race_runner.h"
#include "sim/race_sim.h"

using re::test::check;

RE_TEST(key_bindings_of_control_ini) {
    const std::string text =
        "[Keyboard]\nactive=true\nAccelerate=W\nBrake=S\nTurnLeft=left\nTurnRight=D\nFire=Space\nTrick2=Control 1\n"
        "[Mouse]\nactive=false\nAccelerate=yaxis-\n";
    funk::IniFile ini;
    std::string error;
    check(ini.parse(funk::Blob{reinterpret_cast<const std::uint8_t*>(text.data()), text.size()}, error), error);
    const funk::KeyBindings keys = funk::load_key_bindings(ini);
    check(keys.accelerate == std::vector<int>{'W'} && keys.brake == std::vector<int>{'S'}, "W and S");
    check(keys.turn_left == std::vector<int>{0x25}, "key names match without regard to case");
    check(keys.fire == std::vector<int>{0x20}, "Space");
    const auto keys_of = [](const std::string& ini_text) {
        funk::IniFile file;
        std::string why;
        file.parse(funk::Blob{reinterpret_cast<const std::uint8_t*>(ini_text.data()), ini_text.size()}, why);
        return funk::load_key_bindings(file);
    };
    check(keys_of("[Keyboard]\nAccelerate=W\n").accelerate == std::vector<int>{'W'},
          "without an active key the keyboard is the device");
    check(keys_of("[Keyboard]\nactive=false\nAccelerate=W\n").accelerate.size() == 1,
          "active=false alone does not take the keyboard away");
    check(keys_of("[Keyboard]\nactive=true\nAccelerate=W\n[Mouse]\nactive=true\n").accelerate.size() == 1,
          "the keys can be read while the mouse is active");
    check(funk::key_code("Control") == 0x11 && funk::key_code("1") == '1' && funk::key_code("Nope") == 0, "names");

    const auto only_w = [](int key) { return key == 'W'; };
    check(funk::KeyBindings::down(keys.accelerate, only_w) && !funk::KeyBindings::down(keys.brake, only_w), "down");
    check(funk::KeyBindings::down({0x11, '1'}, [](int key) { return key == 0x11 || key == '1'; }), "a chord");
    check(!funk::KeyBindings::down({0x11, '1'}, [](int key) { return key == '1'; }), "half a chord is not down");
}

namespace {

std::string text_of(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::filesystem::path fresh_folder(const char* name) {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    return folder;
}

// all six sections as the original saves them, the mouse active
constexpr const char* kAllSections =
    "[Keyboard]\r\nactive=false\r\nAccelerate=W Banana\r\nTrick2=Control 1\r\nPauseGame=P\r\n"
    "[Mouse]\r\nactive=true\r\nAccelerate=yaxis-\r\n"
    "[Joystick1]\r\nactive=false\r\nFire=button1 hat-up\r\n"
    "[Joystick2]\r\nactive=false\r\nBrake=nonsense\r\n"
    "[Joystick3]\r\nactive=false\r\n"
    "[Joystick4]\r\nactive=false\r\nTurnLeft=raxis+\r\n";

}  // namespace

RE_TEST(key_bindings_of_all_devices_survive_a_save) {
    const std::filesystem::path game = fresh_folder("funkflitzer_bindings_game");
    const std::filesystem::path save = fresh_folder("funkflitzer_bindings_save");
    std::ofstream(game / "control1.ini", std::ios::binary) << kAllSections;

    // the first save takes over the game's file; no keys, so the mouse stays
    check(funk::save_player_keys(game.string(), save.string(), 1, {}), "save");
    check(text_of(save / "control1.ini") == kAllSections, "the same text");
    check(text_of(game / "control1.ini") == kAllSections, "the game's file stays");

    // bound keys make the keyboard active and keep everything else
    funk::KeyBindings keys;
    keys.accelerate = {'W'};
    keys.fire = {0x11, '1'};
    check(funk::save_player_keys(game.string(), save.string(), 1, keys), "save keys");
    std::string expected = kAllSections;
    expected.replace(expected.find("active=false"), 12, "active=true");
    expected.replace(expected.find("active=true\r\nAccelerate=y"), 11, "active=false");
    expected.insert(expected.find("Trick2="), "Fire=Control 1\r\n");
    check(text_of(save / "control1.ini") == expected, "keyboard active, unknown words kept");

    // the keyboard view: the last active section wins
    check(funk::load_player_keys(game.string(), save.string(), 1).fire == keys.fire, "a chord");
    funk::IniFile ini;
    std::string error;
    const std::string two = "[Mouse]\nactive=true\n[Joystick1]\nactive=TRUE\n";
    check(ini.parse(funk::Blob{reinterpret_cast<const std::uint8_t*>(two.data()), two.size()}, error), error);
    check(funk::load_control_bindings(ini).device == 2, "the last active wins");
    std::filesystem::remove_all(game);
    std::filesystem::remove_all(save);
}

RE_TEST(key_bindings_default_and_parsed_words) {
    const std::filesystem::path save = fresh_folder("funkflitzer_bindings_default");
    check(funk::save_control_bindings(save.string(), 2, funk::default_control_bindings(2)), "save");
    const std::string text = text_of(save / "control2.ini");
    check(text.find("[Keyboard]\r\nactive=true\r\nAccelerate=W\r\nBrake=Y\r\n") == 0, "player 2: " + text);
    check(text.find("[Mouse]\r\nactive=false\r\nAccelerate=yaxis-\r\nBrake=yaxis+\r\nTurnLeft=xaxis-\r\n"
                    "TurnRight=xaxis+\r\nFire=button1\r\n") != std::string::npos,
          "the mouse: " + text);
    std::filesystem::remove_all(save);

    using Type = funk::Binding::Type;
    const auto is = [](int device, const char* word, Type type, int code, int direction) {
        const auto b = funk::parse_binding(device, word);
        return b && b->type == type && b->code == code && b->direction == direction;
    };
    check(is(0, "space", Type::kKey, 0x20, 1) && is(1, "Button8", Type::kButton, 7, 1), "key and button");
    check(is(2, "vaxis-", Type::kAxis, 5, -1) && is(2, "hat-left", Type::kHat, 4, 1), "axis and hat");
    for (const char* word : {"", "button", "button9", "hat-", "qaxis+", "xaxis", "W"})
        check(!funk::parse_binding(1, word), std::string("no binding: ") + word);
    check(!funk::parse_binding(0, "button1"), "the keyboard has keys only");
}

RE_TEST(pause_keys_of_game_ini) {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "funkflitzer_pause_keys";
    std::filesystem::remove_all(folder);
    check(funk::load_pause_keys(folder.string()) == std::vector<int>{'P'}, "P without the file");
    std::filesystem::create_directories(folder);
    const auto keys_of = [&folder](const char* text) {
        std::ofstream(folder / "game.ini") << text;
        return funk::load_pause_keys(folder.string());
    };
    check(keys_of("[Keyboard]\nPauseGame=Control 1\n") == std::vector<int>{0x11, '1'}, "the keys of the file");
    check(keys_of("[Keyboard]\nSavePointText=F11\n") == std::vector<int>{'P'}, "P without a binding");
    std::filesystem::remove_all(folder);
}

RE_TEST(vehicle_input_like_the_control_messages) {
    funk::sim::Vehicle v;
    funk::sim::DriverKeys keys;
    keys.accelerate = keys.brake = true;
    keys.left = keys.right = true;
    v.on_input(keys);
    check(v.throttle == 1.0f && v.wheel == -1.0f, "Accelerate wins over Brake, TurnLeft over TurnRight");

    keys = {};
    keys.brake = true;
    keys.right = true;
    keys.fire = true;
    v.on_input(keys);
    check(v.throttle == -1.0f && v.wheel == 1.0f && (v.unk0x134 & 0x10), "Brake, TurnRight and Fire");

    v.on_input({});
    check(v.throttle == 0.0f && std::signbit(v.throttle), "the release of Brake leaves -0");
    check(v.wheel == 0.0f && !std::signbit(v.wheel) && !(v.unk0x134 & 0x10), "the release of TurnRight leaves +0");
}

// Vehicle::OnInput (0x0041e7f0) with [Prefs] GamePad, which the race gets from the settings of the controls page.
RE_TEST(vehicle_input_with_the_game_pad_switch) {
    funk::sim::RaceSim race;
    race.game_pad = true;
    funk::sim::Vehicle v;
    v.sim = &race;
    funk::sim::DriverKeys keys;
    keys.accelerate = keys.left = true;
    keys.accelerate_value = 0.11f;
    keys.left_value = 0.1f;
    v.on_input(keys);
    check(v.throttle == 1.0f && v.wheel == 0.0f && !std::signbit(v.wheel), "above 0.1 is 1, 0.1 itself is 0");
    keys = {};
    keys.brake = keys.right = true;
    keys.brake_value = 0.5f;
    keys.right_value = 0.3f;
    v.on_input(keys);
    check(v.throttle == -1.0f && v.wheel == 1.0f, "Brake and TurnRight are all or nothing too");
    v.on_input({});
    check(v.throttle == 0.0f && !std::signbit(v.throttle), "no -0 from the release of Brake");

    funk::Prefs prefs;
    prefs.game_pad = 1;
    funk::RaceSetup setup;
    funk::apply_prefs(setup, prefs);
    constexpr bool kAutopilot = false;
    check(funk::sim::options_for(setup, "", 0, kAutopilot).game_pad == 1, "the race gets the switch");
}

// SelectBindingPlayer (0x0042abb0): a joystick that is there stays.
RE_TEST(joystick_that_is_not_there_gives_the_keyboard) {
    funk::ControlBindings bindings;
    bindings.device = funk::kFirstJoystick + 1;
    funk::use_present_device(bindings, [](int index) { return index == 1; });
    check(bindings.device == funk::kFirstJoystick + 1, "Joystick2 is there");
    funk::use_present_device(bindings, [](int index) { return index == 0; });
    check(bindings.device == funk::kKeyboardDevice, "Joystick2 is gone");
}

RE_TEST(driver_keys_from_keyboard_and_pad) {
    funk::sim::DeviceInput input;
    input.pad.accelerate_value = 0.5f;
    input.pad.left_value = 0.25f;
    funk::KeyBindings keys;
    keys.accelerate = {'I'};
    keys.fire = {0x11, 'F'};
    funk::ControlBindings bindings;
    funk::set_keys(bindings, keys);

    input.key_down = [](int key) { return key == 'I' || key == 'F'; };
    funk::sim::DriverKeys d = funk::sim::driver_keys(input, &bindings);
    check(d.accelerate && d.accelerate_value == 1.0f, "a held key counts fully");
    check(d.left && d.left_value == 0.25f, "else the pad value");
    check(!d.brake && !d.right && !d.fire && d.brake_value == 0.0f, "nothing held, half a chord does not fire");

    input.pad.fire = true;
    check(funk::sim::driver_keys(input, &bindings).fire, "fire from the pad");
    input.pad = {};
    input.key_down = [](int key) { return key == 0x11 || key == 'F'; };
    check(funk::sim::driver_keys(input, &bindings).fire, "fire from the chord");

    input.key_down = [](int key) { return key == 'W' || key == re::kVkRight || key == re::kVkSpace; };
    d = funk::sim::driver_keys(input, nullptr);
    check(d.accelerate && d.right && d.fire && !d.brake && !d.left, "without bindings: arrows, W A S D, Space");
}

RE_TEST(mouse_stick_adds_up_and_stays) {
    funk::sim::MouseStick stick;
    stick.move(100, -100);
    check(stick.x == 1.0f && stick.y == -1.0f, "100 pixels are a full deflection");
    stick.move(500, 0);
    check(stick.x == 1.0f, "not more than 1");
    stick.move(0, 0);
    check(stick.x == 1.0f && stick.y == -1.0f, "it does not centre itself");
    stick.move(-50, 150);
    check(std::fabs(stick.x - 0.5f) < 1e-6f && std::fabs(stick.y - 0.5f) < 1e-6f, "back from the end at once");
}

namespace {

// Player 1 with the default bindings and the mouse as the active device.
funk::ControlBindings mouse_bindings() {
    funk::ControlBindings bindings = funk::default_control_bindings(1);
    bindings.device = 1;
    return bindings;
}

std::string& mouse_words(funk::ControlBindings& bindings, funk::DriveControl control) {
    return bindings.words[1][static_cast<std::size_t>(control)];
}

}  // namespace

RE_TEST(driver_keys_from_the_mouse) {
    const funk::ControlBindings bindings = mouse_bindings();
    funk::sim::DeviceInput input;
    input.key_down = [](int) { return true; };
    funk::sim::DriverKeys d = funk::sim::driver_keys(input, &bindings);
    check(!d.accelerate && !d.brake && !d.left && !d.right && !d.fire, "the keyboard is not the device");

    input.mouse.move(0, -100);
    d = funk::sim::driver_keys(input, &bindings);
    check(d.accelerate && d.accelerate_value == 1.0f && !d.brake && !d.left && !d.right, "up accelerates");

    input.mouse = {};
    input.mouse.move(-55, 100);
    d = funk::sim::driver_keys(input, &bindings);
    check(d.brake && d.brake_value == 1.0f && !d.accelerate, "down brakes");
    check(d.left && std::fabs(d.left_value - 0.5f) < 1e-5f && !d.right, "half the way after the dead zone");

    input.mouse = {};
    input.mouse.move(9, -9);
    d = funk::sim::driver_keys(input, &bindings);
    check(!d.right && !d.accelerate, "the dead zone");

    input.mouse_right = true;
    check(!funk::sim::driver_keys(input, &bindings).fire, "button2 does not fire");
    input.mouse_left = true;
    check(funk::sim::driver_keys(input, &bindings).fire, "button1 fires");
}

RE_TEST(driver_keys_from_changed_mouse_bindings) {
    funk::ControlBindings bindings = mouse_bindings();
    mouse_words(bindings, funk::DriveControl::kAccelerate) = "button2 hat-center banana";
    mouse_words(bindings, funk::DriveControl::kBrake) = "button1 yaxis+";
    mouse_words(bindings, funk::DriveControl::kTurnLeft) = "zaxis- hat-up";
    mouse_words(bindings, funk::DriveControl::kFire) = "xaxis+";
    funk::sim::DeviceInput input;
    input.key_down = [](int) { return false; };
    input.mouse_right = true;
    input.mouse.move(60, 55);
    funk::sim::DriverKeys d = funk::sim::driver_keys(input, &bindings);
    check(d.accelerate && d.accelerate_value == 1.0f, "a button counts fully, words without a meaning are left out");
    check(!d.brake && !d.left && !d.fire, "half a chord, what a mouse does not have, an axis before its end");

    input.mouse_left = true;
    input.mouse.move(100, 0);
    d = funk::sim::driver_keys(input, &bindings);
    check(d.brake && std::fabs(d.brake_value - 0.5f) < 1e-5f, "the axis of a chord gives the value");
    check(d.fire, "an axis at its end fires");
}

RE_TEST(key_bindings_reach_the_driving_device) {
    funk::ControlBindings bindings = mouse_bindings();
    funk::set_keys(bindings, {});
    check(bindings.device == 1, "without keys the mouse stays");
    funk::KeyBindings keys;
    keys.accelerate = {'Q'};
    funk::set_keys(bindings, keys);
    funk::sim::DeviceInput input;
    input.key_down = [](int key) { return key == 'Q'; };
    check(bindings.device == 0 && funk::sim::driver_keys(input, &bindings).accelerate, "a bound key takes over");
}

RE_TEST_DATA(sim_race_with_a_human_car_ends) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.vehicle_count = 4;
    options.human = true;
    options.autopilot = true;
    options.laps = 1;  // RCRacers.ini holds what the game last saved
    funk::sim::RaceSim sim;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    check(sim.vehicles[0].is_human() && sim.vehicles[1].is_computer(), "vehicle 0 is the human one");
    check(sim.vehicles[0].levels[0] == 2, "the profile levels are raised to the RaceComputer minimum");

    while (!sim.is_over() && sim.frames < 6000) sim.step();
    check(sim.is_over(), "the race is over, frame " + std::to_string(sim.frames));
    bool places[5] = {false, false, false, false, false};
    for (const funk::sim::Vehicle& v : sim.vehicles) {
        check(v.is_finished() && v.view_time > 0 && v.view_laps == 1, "every vehicle has a time");
        if (v.view_rank >= 1 && v.view_rank <= 4) places[v.view_rank] = true;
    }
    check(places[1] && places[2] && places[3] && places[4], "four different places");
}

RE_TEST(joystick_values_as_the_original_scales_them) {
    check(funk::device_axis(-0x8000) == -1.0f && funk::device_axis(0) == 0.0f, "the low end and the middle");
    check(funk::device_axis(0x7fff) == 32767.0f / 32768.0f, "the high end stays below 1");
    struct Case {
        unsigned angle;
        int hat;
    };
    // 31500: up and left at once counts as right
    for (const Case& c : {Case{0, 1}, Case{4499, 1}, Case{4500, 2}, Case{9000, 2}, Case{13500, 3}, Case{18000, 3},
                          Case{22500, 4}, Case{27000, 4}, Case{31499, 4}, Case{31500, 2}, Case{35999, 2},
                          Case{36000, 0}, Case{0xffff, 0}, Case{0xffffffff, 0}})
        check(funk::device_hat(c.angle) == c.hat, "hat at " + std::to_string(c.angle));
}

RE_TEST(driver_keys_from_the_joystick) {
    funk::ControlBindings bindings = funk::default_control_bindings(1);
    bindings.device = 2;
    funk::sim::DeviceInput input;
    input.key_down = [](int) { return true; };
    input.mouse.move(100, 100);
    input.mouse_left = true;
    input.pad.accelerate_value = input.pad.right_value = 1.0f;
    input.pad.fire = true;
    funk::sim::DriverKeys d = funk::sim::driver_keys(input, &bindings);
    check(!d.accelerate && !d.brake && !d.left && !d.right && !d.fire, "keyboard, mouse and pad are not the device");

    input.joystick.axis = {-0.55f, -1.0f};
    input.joystick.buttons = 1;
    d = funk::sim::driver_keys(input, &bindings);
    check(d.accelerate && d.accelerate_value == 1.0f && !d.brake, "yaxis- accelerates");
    check(d.left && std::fabs(d.left_value - 0.5f) < 1e-5f && !d.right, "half the way after the dead zone");
    check(d.fire, "button1 fires");

    input.joystick.axis = {0.1f, 0.0f};
    input.joystick.buttons = 2;
    d = funk::sim::driver_keys(input, &bindings);
    check(!d.right && !d.fire, "the dead zone, button2 does not fire");

    bindings.device = 0;
    input.key_down = [](int) { return false; };
    d = funk::sim::driver_keys(input, &bindings);
    check(d.accelerate && d.right && d.fire, "with the keyboard the pad still drives");
}

// ControlMap::ScaleAxis (0x0044f810)
RE_TEST(tuning_scale_axis) {
    using funk::sim::scale_axis;
    check(scale_axis(0.0f, 10, 100) == 0.0f && scale_axis(0.09f, 10, 100) == 0.0f, "nothing in the dead spot");
    check(std::fabs(scale_axis(1.5f, 10, 100) - 1.5f / 0.9f + 0.1f / 0.9f) < 1e-4f,
          "past the range it goes on, no clamp");
    check(std::fabs(scale_axis(0.55f, 10, 100) - 0.5f) < 1e-5f, "linear between the dead spot and the range");
    check(scale_axis(1.0f, 10, 100) == 1.0f, "1 at the range");
    check(std::fabs(scale_axis(0.5f, 0, 50) - 1.0f) < 1e-5f, "a range of 50 is full at half");
    check(std::fabs(scale_axis(0.3f, 20, 60) - 0.25f) < 1e-5f, "dead spot 20, range 60");
    check(scale_axis(0.3f, 40, 40) == 0.0f && std::fabs(scale_axis(0.5f, 40, 40) - 10.0f) < 1e-3f,
          "no width: the original's 100 times");
    check(scale_axis(0.0f, 0, 100) == 0.0f, "no dead spot, no deflection");
}

RE_TEST(tuning_changes_what_the_joystick_holds) {
    funk::ControlBindings bindings = funk::default_control_bindings(1);
    bindings.device = 2;
    funk::sim::DeviceInput input;
    input.key_down = [](int) { return false; };
    input.joystick.axis = {-0.55f, -1.0f};
    funk::sim::DriverKeys d = funk::sim::driver_keys(input, &bindings);
    check(std::fabs(d.left_value - 0.5f) < 1e-5f, "the defaults");
    input.tuning[2] = {0, 50};  // TurnLeft
    input.joystick.axis = {-0.5f, -1.0f};
    d = funk::sim::driver_keys(input, &bindings);
    check(std::fabs(d.left_value - 1.0f) < 1e-5f, "a range of 50 turns fully at 0.5");
    check(d.accelerate_value == 1.0f, "accelerate has its own");
    input.tuning[0] = {50, 100};  // Accelerate: -1 is at the end whatever the dead spot
    input.joystick.axis = {0.0f, -0.75f};
    d = funk::sim::driver_keys(input, &bindings);
    check(std::fabs(d.accelerate_value - 0.5f) < 1e-5f, "the dead spot of accelerate");
}

// LoadSettings (0x42e830) and SaveSettings (0x42ebf0) keep [Tuning] of accelerate, brake and TurnLeft only
RE_TEST(tuning_is_saved_without_turn_right) {
    const std::string dir = (std::filesystem::temp_directory_path() / "funkflitzer_test_tuning").string();
    std::filesystem::remove_all(dir);
    funk::Prefs prefs;
    prefs.tuning = {funk::AxisTuning{20, 80}, funk::AxisTuning{30, 70}, funk::AxisTuning{40, 60},
                    funk::AxisTuning{40, 60}};
    check(prefs.save(dir), "save");
    const funk::Prefs back = funk::Prefs::load("", dir);
    check(back.tuning[0].dead_spot == 20 && back.tuning[0].range == 80, "accelerate");
    check(back.tuning[1].dead_spot == 30 && back.tuning[1].range == 70, "brake");
    check(back.tuning[2].dead_spot == 40 && back.tuning[2].range == 60, "TurnLeft");
    check(back.tuning[3].dead_spot == 10 && back.tuning[3].range == 100, "TurnRight starts at the defaults");
    std::filesystem::remove_all(dir);
}

RE_TEST(driver_keys_from_changed_joystick_bindings) {
    funk::ControlBindings bindings;
    bindings.device = 5;  // Joystick4
    bindings.active_words(funk::DriveControl::kAccelerate) = "button8";
    bindings.active_words(funk::DriveControl::kBrake) = "vaxis+";
    bindings.active_words(funk::DriveControl::kTurnLeft) = "hat-left";
    bindings.active_words(funk::DriveControl::kTurnRight) = "hat-right";
    bindings.active_words(funk::DriveControl::kFire) = "button3 hat-right";
    funk::sim::DeviceInput input;
    input.joystick.axis[5] = 1.0f;
    input.joystick.buttons = 0x84;
    input.joystick.hat = funk::device_hat(27000);
    funk::sim::DriverKeys d = funk::sim::driver_keys(input, &bindings);
    check(d.accelerate && d.accelerate_value == 1.0f && d.brake && d.brake_value == 1.0f, "the last button and axis");
    check(d.left && d.left_value == 1.0f && !d.right && !d.fire, "the hat to the left, half a chord");

    input.joystick.hat = funk::device_hat(31500);
    d = funk::sim::driver_keys(input, &bindings);
    check(d.right && !d.left && d.fire, "up and left is right, as in the original");
}
