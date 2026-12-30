// A human driver: the keys of control1.ini, the control messages of Vehicle::OnInput and a race that ends.
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "data/controls.h"
#include "re/test.h"
#include "re/vk.h"
#include "sim/driver_input.h"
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
    check(keys_of("[Keyboard]\nactive=true\nAccelerate=W\n[Mouse]\nactive=true\n").accelerate.empty(),
          "a later active device wins");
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

RE_TEST(driver_keys_from_keyboard_and_pad) {
    funk::PadButtons pad;
    pad.accelerate_value = 0.5f;
    pad.left_value = 0.25f;
    funk::KeyBindings keys;
    keys.accelerate = {'I'};
    keys.fire = {'F'};

    const auto holds_i = [](int key) { return key == 'I'; };
    funk::sim::DriverKeys d = funk::sim::driver_keys(holds_i, &keys, pad);
    check(d.accelerate && d.accelerate_value == 1.0f, "a held key counts fully");
    check(d.left && d.left_value == 0.25f, "else the pad value");
    check(!d.brake && !d.right && !d.fire && d.brake_value == 0.0f, "nothing held");

    check(funk::sim::driver_keys([](int key) { return key == 'F'; }, &keys, {}).fire, "fire from the key");
    pad.fire = true;
    check(funk::sim::driver_keys(holds_i, &keys, pad).fire, "fire from the pad");

    const auto holds_w_and_right = [](int key) { return key == 'W' || key == re::kVkRight || key == re::kVkSpace; };
    d = funk::sim::driver_keys(holds_w_and_right, nullptr, {});
    check(d.accelerate && d.right && d.fire && !d.brake && !d.left, "without bound keys: arrows, W A S D, Space");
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
