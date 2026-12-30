// The cheat words of the original (flow/cheats.h) and what MONEY and WIN do.
#include <string>
#include <vector>

#include "flow/cheats.h"
#include "re/test.h"
#include "re/vk.h"
#include "sim/race_sim.h"

using re::test::check;

namespace {

constexpr int kSoundOn = 0xbc6;
constexpr int kSoundOff = 0xbc7;

// What the last character of `text` completes.
funk::Cheats::Toggle type(funk::Cheats& cheats, const std::string& text) {
    funk::Cheats::Toggle last;
    for (const char c : text) last = cheats.key(0, c);
    return last;
}

struct Word {
    const char* text;
    bool funk::Cheats::* on;
};

const std::vector<Word> kWords{
    {"MONEY", &funk::Cheats::money},   {"WIN", &funk::Cheats::win},           {"BOUNCY", &funk::Cheats::bouncy},
    {"STICKY", &funk::Cheats::sticky}, {"SLIPPERY", &funk::Cheats::slippery}, {"TURBO", &funk::Cheats::turbo},
    {"WAR", &funk::Cheats::war},       {"GHOST", &funk::Cheats::ghost},       {"HITME", &funk::Cheats::hitme},
    {"MOON", &funk::Cheats::moon},     {"HEAVY", &funk::Cheats::heavy}};

// One computer car and the player on frogpond for one lap, the step where the race runs.
void load_race(funk::sim::RaceSim& sim, const std::string& game_dir, const std::string& name) {
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    options.vehicle_count = 2;
    options.human = true;
    options.human_name = name;
    options.laps = 1;
    std::string error;
    check(sim.load(options, error), "load: " + error);
    sim.sound.enabled = true;
    for (int i = 0; i < 1000 && !sim.running; ++i) sim.step();
    check(sim.running, "the race starts");
}

}  // namespace

RE_TEST(cheats_every_word_switches_on_and_off) {
    for (const Word& word : kWords) {
        funk::Cheats cheats;
        const funk::Cheats::Toggle on = type(cheats, word.text);
        check(on.message == std::string(word.text) + " aktiviert", on.message);
        check(on.sound == kSoundOn && cheats.*word.on, std::string(word.text) + " is on");
        const funk::Cheats::Toggle off = type(cheats, word.text);
        check(off.message == std::string(word.text) + " deaktiviert", off.message);
        check(off.sound == kSoundOff && !(cheats.*word.on), std::string(word.text) + " is off");
    }
}

RE_TEST(cheats_take_small_letters) {
    funk::Cheats cheats;
    check(type(cheats, "Win").message == "WIN aktiviert", "mixed case");
}

// A letter that does not fit starts the word over and is not taken as its first letter.
RE_TEST(cheats_a_wrong_letter_starts_the_word_over) {
    funk::Cheats cheats;
    check(type(cheats, "MMONEY").message.empty() && !cheats.money, "the second M is lost with the first");
    check(type(cheats, "MONXEY").message.empty(), "a wrong letter in the middle");
    check(type(cheats, "MONEY").message == "MONEY aktiviert", "and from the start it works");
}

RE_TEST(cheats_a_key_without_character_starts_the_word_over) {
    funk::Cheats cheats;
    for (const int vk : {re::kVkLeft, re::kVkShift, re::kVkEscape, re::kVkF1}) {
        type(cheats, "WI");
        cheats.key(vk, 0);
        check(type(cheats, "N").message.empty(), "after the key " + std::to_string(vk));
    }
    // the key of a letter comes before its character and changes nothing
    type(cheats, "WI");
    cheats.key('N', 0);
    check(type(cheats, "N").message == "WIN aktiviert", "a letter key");
}

RE_TEST(cheats_only_for_the_player_i_cheat) {
    check(funk::may_cheat("i cheat") && funk::may_cheat("I Cheat"), "the name in any case");
    check(!funk::may_cheat("i cheat2") && !funk::may_cheat("i chea") && !funk::may_cheat(""), "no other name");
}

RE_TEST_DATA(cheats_win_ends_the_race_for_i_cheat) {
    funk::sim::RaceSim sim;
    load_race(sim, game_dir, "I Cheat");
    for (const char c : std::string("win")) sim.type_cheat(0, c);
    check(sim.message == "WIN aktiviert" && sim.message_end == sim.frames + 180, sim.message);
    const auto commands = sim.sound.take();
    check(!commands.empty() && commands.back().sound == kSoundOn, "the sound of a cheat");
    sim.step();
    const funk::sim::Vehicle& player = sim.vehicles[0];
    check(player.is_finished() && player.rank == 1, "the player is first and done");
    check(!sim.cheats.win, "WIN is used up");
    sim.step();
    check(sim.is_over(), "the race is over");
    std::string error;
    funk::sim::SimOptions options;
    options.game_dir = game_dir;
    check(sim.load(options, error), "load: " + error);
    check(sim.message.empty(), "a new race starts without the message");
}

RE_TEST_DATA(cheats_win_does_nothing_for_another_name) {
    funk::sim::RaceSim sim;
    load_race(sim, game_dir, "Homer");
    for (const char c : std::string("WIN")) sim.type_cheat(0, c);
    sim.step();
    check(!sim.vehicles[0].is_finished() && !sim.is_over(), "the race goes on");
    check(sim.cheats.win, "WIN stays on");
}
