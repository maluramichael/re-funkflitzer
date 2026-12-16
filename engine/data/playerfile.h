#pragma once
// Saved players (player/<name>.dat): the version 0x57 as a 32-bit value, then the Profile struct as the game keeps it
// in memory (Profile::Read and Save in src/menus/playerfile.cpp, Profile and Players in src/sim/players.h), 0x1530
// bytes. The cup under way (Profile::m_cup, at +0x68) is saved with the player.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

// One of the sixteen players of a cup (PlayerEntry, 0x34 bytes).
struct CupPlayer {
    std::string name;
    std::int32_t car = 0;
    std::int32_t color = 0;
    std::int32_t credits = 0;
    std::int32_t points = 0;
    std::int32_t heat = 0;  // of four players
    std::int32_t position = 0;
    std::int32_t time = 0;  // of the last race
    std::int32_t laps = 0;
    std::int32_t prize = 0;
    std::int32_t gain = 0;
};

// A track of the cup (ScriptInfo, 0xf8 bytes).
struct CupTrack {
    std::string name;
    std::string title;
    std::string description;
    std::int32_t unknown = 0;  // +0xf4
};

// The cup under way (Players, 0x14c8 bytes).
struct Cup {
    bool active = false;  // +0x00
    std::int32_t mode = 0;
    std::vector<CupTrack> tracks;  // track_count of the 18 slots
    std::int32_t current = 0;      // the track being driven
    std::int32_t in_heats = 0;
    std::vector<CupPlayer> players;  // count of the 16 slots
};

struct PlayerFile {
    std::string name;                                     // up to 11 characters
    std::int32_t car = 0;                                 // 1 to 4
    std::array<std::int32_t, 4> colors{};                 // of each car, 1 to 6
    std::array<std::array<std::int32_t, 3>, 4> levels{};  // by car type: tires, shocks and motor
    std::int32_t credits = 0;
    std::int32_t difficulty = 0;  // 0 = easy
    std::int32_t races = 0;
    std::int32_t wins = 0;
    std::int32_t won_cup = 0;
    std::int32_t won_place = 0;  // in the finished cup won_cup, 0 = none
    Cup cup;
    std::vector<std::uint8_t> raw;  // the file as read; writing patches the fields above into it
};

// memset of Players::Begin and Clear (0x427df0, 0x427eb0): the cup and every byte of it in the file become zero.
void clear_cup(PlayerFile& player);

bool read_player_file(Blob dat, PlayerFile& out, std::string& error);

// A new player as Profile::Read (0x42e270) makes one when there is no file: car 2, every colour 1.
PlayerFile new_player(const std::string& name);
// Profile::Save (0x42e630): the version and the Profile. A file read before comes back byte for byte.
std::vector<std::uint8_t> write_player_file(const PlayerFile& player);
// GetPlayerFile (0x42e1e0): every character that is not a letter or digit becomes an underscore, then ".dat".
std::string player_file_name(const std::string& name);

}  // namespace funk
