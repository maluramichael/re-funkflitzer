#include "data/playerfile.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace funk {
namespace {

constexpr std::uint32_t kVersion = 0x57;
constexpr std::size_t kProfileSize = 0x68 + 0x14c8;
constexpr std::size_t kCupAt = 4 + 0x68;  // behind the version
constexpr std::size_t kTrackSize = 0xf8;
constexpr std::size_t kEntrySize = 0x34;
constexpr int kMaxTracks = 18;
constexpr int kMaxPlayers = 16;

template <class T>
T read(Blob b, std::size_t at) {
    T v{};
    std::memcpy(&v, b.data + at, sizeof(v));
    return v;
}

// A fixed size text field: up to the first zero byte, the rest of the field is whatever the game had in memory.
std::string text(Blob b, std::size_t at, std::size_t size) {
    const char* p = reinterpret_cast<const char*>(b.data + at);
    return std::string(p, strnlen(p, size));
}

int limit(int value, int low, int high) {
    return std::min(std::max(value, low), high);
}

}  // namespace

bool read_player_file(Blob dat, PlayerFile& out, std::string& error) {
    out = {};
    if (dat.size != 4 + kProfileSize) {
        error = "a player file has 0x" + std::to_string(4 + kProfileSize) + " bytes";
        return false;
    }
    if (read<std::uint32_t>(dat, 0) != kVersion) {
        error = "not version 0x57";
        return false;
    }
    const std::size_t p = 4;  // the Profile
    out.raw.assign(dat.data, dat.data + dat.size);
    out.name = text(dat, p, 11);
    out.car = limit(read<std::int32_t>(dat, p + 0x0c), 1, 4);  // Profile::Read limits car and colours
    for (std::size_t i = 0; i < 4; ++i) {
        out.colors[i] = limit(read<std::int32_t>(dat, p + 0x10 + i * 4), 1, 6);
        for (std::size_t j = 0; j < 3; ++j) out.levels[i][j] = read<std::int32_t>(dat, p + 0x20 + (i * 3 + j) * 4);
    }
    out.credits = read<std::int32_t>(dat, p + 0x50);
    out.difficulty = read<std::int32_t>(dat, p + 0x54);
    out.races = read<std::int32_t>(dat, p + 0x58);
    out.wins = read<std::int32_t>(dat, p + 0x5c);
    out.won_cup = read<std::int32_t>(dat, p + 0x60);
    out.won_place = read<std::int32_t>(dat, p + 0x64);

    Cup& cup = out.cup;
    cup.active = dat.data[kCupAt] != 0;
    cup.mode = read<std::int32_t>(dat, kCupAt + 4);
    const auto track_count = read<std::int32_t>(dat, kCupAt + 0x1178);
    cup.current = read<std::int32_t>(dat, kCupAt + 0x117c);
    cup.in_heats = read<std::int32_t>(dat, kCupAt + 0x1180);
    const auto player_count = read<std::int32_t>(dat, kCupAt + 0x14c4);
    if (track_count < 0 || track_count > kMaxTracks || player_count < 0 || player_count > kMaxPlayers) {
        error = "cup with " + std::to_string(track_count) + " tracks and " + std::to_string(player_count) + " players";
        return false;
    }
    for (int i = 0; i < track_count; ++i) {
        const std::size_t t = kCupAt + 8 + static_cast<std::size_t>(i) * kTrackSize;
        cup.tracks.push_back({text(dat, t, 0x0c), text(dat, t + 0x0c, 0x20), text(dat, t + 0x2c, 0xc8),
                              read<std::int32_t>(dat, t + 0xf4)});
    }
    for (int i = 0; i < player_count; ++i) {
        const std::size_t e = kCupAt + 0x1184 + static_cast<std::size_t>(i) * kEntrySize;
        CupPlayer player;
        player.name = text(dat, e, 0x0c);
        player.car = read<std::int32_t>(dat, e + 0x0c);
        player.color = read<std::int32_t>(dat, e + 0x10);
        player.credits = read<std::int32_t>(dat, e + 0x14);
        player.points = read<std::int32_t>(dat, e + 0x18);
        player.heat = read<std::int32_t>(dat, e + 0x1c);
        player.position = read<std::int32_t>(dat, e + 0x20);
        player.time = read<std::int32_t>(dat, e + 0x24);
        player.laps = read<std::int32_t>(dat, e + 0x28);
        player.prize = read<std::int32_t>(dat, e + 0x2c);
        player.gain = read<std::int32_t>(dat, e + 0x30);
        cup.players.push_back(std::move(player));
    }
    return true;
}

PlayerFile new_player(const std::string& name) {
    PlayerFile player;
    player.name = name.substr(0, 11);
    player.car = 2;
    player.colors.fill(1);
    return player;
}

std::vector<std::uint8_t> write_player_file(const PlayerFile& player) {
    std::vector<std::uint8_t> out = player.raw;
    if (out.size() != 4 + kProfileSize) {
        out.assign(4 + kProfileSize, 0);
        std::memcpy(out.data(), &kVersion, 4);
    }
    const std::size_t p = 4;
    auto put = [&](std::size_t at, std::int32_t v) { std::memcpy(out.data() + at, &v, 4); };
    if (text(Blob{out.data(), out.size()}, p, 11) != player.name) {  // else keep what the game left behind the name
        std::memset(out.data() + p, 0, 12);
        std::memcpy(out.data() + p, player.name.data(), std::min<std::size_t>(player.name.size(), 11));
    }
    put(p + 0x0c, player.car);
    for (std::size_t i = 0; i < 4; ++i) {
        put(p + 0x10 + i * 4, player.colors[i]);
        for (std::size_t j = 0; j < 3; ++j) put(p + 0x20 + (i * 3 + j) * 4, player.levels[i][j]);
    }
    put(p + 0x50, player.credits);
    put(p + 0x54, player.difficulty);
    put(p + 0x58, player.races);
    put(p + 0x5c, player.wins);
    put(p + 0x60, player.won_cup);
    put(p + 0x64, player.won_place);

    // the cup: a text field keeps the bytes behind its end when the text is the same, as the name above
    auto put_text = [&](std::size_t at, std::size_t size, const std::string& s) {
        if (text(Blob{out.data(), out.size()}, at, size) == s) return;
        std::memset(out.data() + at, 0, size);
        std::memcpy(out.data() + at, s.data(), std::min(s.size(), size - 1));
    };
    const Cup& cup = player.cup;
    const int track_count = std::min<int>(static_cast<int>(cup.tracks.size()), kMaxTracks);
    const int player_count = std::min<int>(static_cast<int>(cup.players.size()), kMaxPlayers);
    if ((out[kCupAt] != 0) != cup.active) out[kCupAt] = cup.active ? 1 : 0;
    put(kCupAt + 4, cup.mode);
    for (int i = 0; i < track_count; ++i) {
        const std::size_t t = kCupAt + 8 + static_cast<std::size_t>(i) * kTrackSize;
        const CupTrack& track = cup.tracks[static_cast<std::size_t>(i)];
        put_text(t, 0x0c, track.name);
        put_text(t + 0x0c, 0x20, track.title);
        put_text(t + 0x2c, 0xc8, track.description);
        put(t + 0xf4, track.unknown);
    }
    put(kCupAt + 0x1178, track_count);
    put(kCupAt + 0x117c, cup.current);
    put(kCupAt + 0x1180, cup.in_heats);
    for (int i = 0; i < player_count; ++i) {
        const std::size_t e = kCupAt + 0x1184 + static_cast<std::size_t>(i) * kEntrySize;
        const CupPlayer& entry = cup.players[static_cast<std::size_t>(i)];
        put_text(e, 0x0c, entry.name);
        put(e + 0x0c, entry.car);
        put(e + 0x10, entry.color);
        put(e + 0x14, entry.credits);
        put(e + 0x18, entry.points);
        put(e + 0x1c, entry.heat);
        put(e + 0x20, entry.position);
        put(e + 0x24, entry.time);
        put(e + 0x28, entry.laps);
        put(e + 0x2c, entry.prize);
        put(e + 0x30, entry.gain);
    }
    put(kCupAt + 0x14c4, player_count);
    return out;
}

void clear_cup(PlayerFile& player) {
    player.cup = {};
    if (player.raw.size() == 4 + kProfileSize)
        std::fill(player.raw.begin() + static_cast<std::ptrdiff_t>(kCupAt), player.raw.end(), std::uint8_t{0});
}

std::string player_file_name(const std::string& name) {
    std::string out;
    for (const char c : name) out += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
    return out + ".dat";
}

}  // namespace funk
