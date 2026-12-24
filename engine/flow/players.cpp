#include "flow/players.h"
#include "re/ci_path.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "data/inifile.h"

namespace funk {

namespace {

std::vector<std::uint8_t> slurp(const std::string& path) {
    std::ifstream in(re::ci_path(path), std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::string trimmed(const std::string& s) {
    const auto first = s.find_first_not_of(" \t");
    if (first == std::string::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t") - first + 1);
}

bool same_file(const std::string& a, const std::string& b) {
    const std::string x = player_file_name(a), y = player_file_name(b);
    return x.size() == y.size() && std::equal(x.begin(), x.end(), y.begin(), [](char l, char r) {
               return std::tolower(static_cast<unsigned char>(l)) == std::tolower(static_cast<unsigned char>(r));
           });
}

}  // namespace

PlayerBook::PlayerBook(std::string game_dir, std::string save_dir)
    : game_dir_(std::move(game_dir)), save_dir_(std::move(save_dir)) {
    const auto text = slurp(game_dir_ + "/RCRacers.ini");
    IniFile ini;
    std::string error;
    if (!text.empty() && ini.parse({text.data(), text.size()}, error)) {
        for (int seat = 1; seat <= 2; ++seat) {
            const std::string name = ini.get_string("Player", "Player" + std::to_string(seat), "");
            if (!name.empty()) seats_[seat] = name.substr(0, 11);
        }
    }
}

// 0x0042e1b0
std::string PlayerBook::default_name(int seat) {
    return seat ? ("Spieler" + std::to_string(seat)).substr(0, 10) : "Spieler";
}

// 0x0042e5e0
PlayerFile PlayerBook::load(int seat) const {
    const auto it = seats_.find(seat);
    return read(it == seats_.end() ? std::string() : it->second);
}

// 0x0042e270
PlayerFile PlayerBook::read(const std::string& name) const {
    const auto kept = saved_.find(player_file_name(name));
    if (kept != saved_.end()) return kept->second;
    for (const std::string& dir : {save_dir_, game_dir_ + "/player"}) {
        if (dir.empty()) continue;
        const auto bytes = slurp(dir + "/" + player_file_name(name));
        PlayerFile player;
        std::string error;
        if (!bytes.empty() && read_player_file({bytes.data(), bytes.size()}, player, error)) return player;
    }
    return new_player(name);
}

// 0x0042e6e0
bool PlayerBook::name_used(int seat, const std::string& name) const {
    for (const auto& [number, other] : seats_) {
        if (number < seat && same_file(other, name)) return true;
    }
    return false;
}

// 0x0042e790
bool PlayerBook::register_player(int seat, PlayerFile& player) {
    player.name = trimmed(player.name);
    if (player.name.empty()) player.name = default_name(seat);
    if (name_used(seat, player.name)) return false;
    seats_[seat] = player.name;
    return true;
}

// 0x0042e630
bool PlayerBook::save(const PlayerFile& player) const {
    saved_[player_file_name(player.name)] = player;
    if (save_dir_.empty()) return false;
    std::error_code ignored;
    std::filesystem::create_directories(save_dir_, ignored);
    const auto bytes = write_player_file(player);
    std::ofstream out(save_dir_ + "/" + player_file_name(player.name), std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

bool PlayerBook::remove(const std::string& name) const {
    const std::string file = player_file_name(name);
    saved_.erase(file);
    std::error_code ignored;
    if (!save_dir_.empty()) std::filesystem::remove(save_dir_ + "/" + file, ignored);
    return !std::filesystem::exists(re::ci_path(game_dir_ + "/player/" + file), ignored);
}

std::vector<std::string> PlayerBook::names() const {
    std::vector<std::string> out;
    std::error_code ignored;
    for (const std::string& dir : {game_dir_ + "/player", save_dir_}) {
        if (dir.empty() || dir == "/player") continue;
        for (const auto& e : std::filesystem::directory_iterator(re::ci_path(dir), ignored)) {
            if (e.path().extension() == ".dat") out.push_back(e.path().stem().string());
        }
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

}  // namespace funk
