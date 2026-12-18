// Saved players (player/*.dat).
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "data/playerfile.h"
#include "re/test.h"

using re::test::check;

namespace {

std::vector<std::uint8_t> slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// Not every copy of the game has every saved player: a case then says so and leaves it out.
bool missing(const std::string& path) {
    if (std::filesystem::exists(path)) return false;
    std::printf("skip  no %s\n", path.c_str());
    return true;
}

void put(std::vector<std::uint8_t>& b, std::size_t at, std::int32_t v) {
    std::memcpy(&b[at], &v, 4);
}

// An empty profile "Ann" with a cup of one track and one player.
std::vector<std::uint8_t> made_up_player() {
    std::vector<std::uint8_t> b(4 + 0x1530, 0);
    put(b, 0, 0x57);
    std::memcpy(&b[4], "Ann\0junk", 8);
    put(b, 4 + 0x0c, 9);  // car, limited to 4
    put(b, 4 + 0x10, 3);
    put(b, 4 + 0x20 + 4 * 4, 7);  // levels of car 2, shocks
    put(b, 4 + 0x50, 1234);
    const std::size_t cup = 4 + 0x68;
    b[cup] = 1;
    put(b, cup + 0x1178, 1);
    std::memcpy(&b[cup + 8], "FROGPOND", 8);
    std::memcpy(&b[cup + 8 + 0x0c], "Froschteich", 11);
    put(b, cup + 0x14c4, 1);
    std::memcpy(&b[cup + 0x1184], "Bob", 3);
    put(b, cup + 0x1184 + 0x18, 25);
    return b;
}

}  // namespace

RE_TEST(player_file_made_up) {
    const auto bytes = made_up_player();
    funk::PlayerFile player;
    std::string error;
    check(funk::read_player_file({bytes.data(), bytes.size()}, player, error), "read: " + error);
    check(player.name == "Ann" && player.car == 4 && player.colors[0] == 3 && player.colors[1] == 1,
          "name, car limited to 4, colours limited to 1 to 6");
    check(player.levels[1][1] == 7 && player.credits == 1234, "levels and credits");
    check(player.cup.active && player.cup.tracks.size() == 1 && player.cup.tracks[0].name == "FROGPOND" &&
              player.cup.tracks[0].title == "Froschteich",
          "cup track");
    check(player.cup.players.size() == 1 && player.cup.players[0].name == "Bob" && player.cup.players[0].points == 25,
          "cup player");
}

RE_TEST(player_file_rejects_bad_files) {
    auto bytes = made_up_player();
    funk::PlayerFile player;
    std::string error;
    check(!funk::read_player_file({bytes.data(), bytes.size() - 1}, player, error), "too short");
    auto version = bytes;
    version[0] = 0x56;
    check(!funk::read_player_file({version.data(), version.size()}, player, error), "other version");
    put(bytes, 4 + 0x68 + 0x14c4, 17);  // 17 players do not fit the cup
    check(!funk::read_player_file({bytes.data(), bytes.size()}, player, error), "too many players");
}

RE_TEST_DATA(game_players) {
    funk::PlayerFile player;
    std::string error;
    if (const std::string path = game_dir + "/player/rene.dat"; !missing(path)) {
        const auto bytes = slurp(path);
        check(funk::read_player_file({bytes.data(), bytes.size()}, player, error), "rene.dat: " + error);
        check(player.name == "rene" && player.car == 1 && player.colors[0] == 2, "rene");
        check(!player.cup.active && player.cup.tracks.empty() && player.cup.players.empty(), "no cup under way");
    }
    if (const std::string path = game_dir + "/player/Michael.dat"; !missing(path)) {
        const auto saved = slurp(path);
        check(funk::read_player_file({saved.data(), saved.size()}, player, error), "Michael.dat: " + error);
        check(player.name == "Michael" && player.cup.active && player.cup.tracks.size() == 4 &&
                  player.cup.players.size() == 16 && player.cup.in_heats == 1,
              "Michael has a cup under way: 4 tracks, 16 players, in the heats");
    }
}

RE_TEST_DATA(player_file_writes_what_it_read) {
    for (const char* file : {"rene.dat", "Michael.dat"}) {
        const std::string path = game_dir + "/player/" + file;
        if (missing(path)) continue;
        const auto bytes = slurp(path);
        funk::PlayerFile player;
        std::string error;
        check(funk::read_player_file({bytes.data(), bytes.size()}, player, error), error);
        check(funk::write_player_file(player) == bytes, std::string(file) + " comes back byte for byte");
    }
}

RE_TEST(player_file_new_player) {
    funk::PlayerFile player = funk::new_player("Zoe Zoe");
    player.difficulty = 1;
    const auto bytes = funk::write_player_file(player);
    funk::PlayerFile back;
    std::string error;
    check(bytes.size() == 4 + 0x1530 && funk::read_player_file({bytes.data(), bytes.size()}, back, error), error);
    check(back.name == "Zoe Zoe" && back.car == 2 && back.colors[3] == 1 && back.difficulty == 1, "fields");
    check(funk::player_file_name("Zoe Zoe-1") == "Zoe_Zoe_1.dat", "name of the file");
}
