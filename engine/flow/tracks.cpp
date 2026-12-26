#include "flow/tracks.h"
#include "re/ci_path.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "data/script.h"

namespace funk {

namespace {
// g_trackNames (0x46b5e0)
const char* const kCupTracks[8] = {"FROGPOND", "UNDERCON", "HILLBILLY", "BACKYARD",
                                   "EXTREME",  "MINIGOLF", "HAUNTED",   "ULTIMATE"};

bool same(const std::string& a, const std::string& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char l, char r) {
               return std::tolower(static_cast<unsigned char>(l)) == std::tolower(static_cast<unsigned char>(r));
           });
}

// Data/<name>.cs into `out`, false if it cannot be read.
bool read_track(const std::string& game_dir, const std::string& name, TrackInfo& out) {
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::ifstream in(re::ci_path(game_dir + "/Data/" + lower + ".cs"), std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    ScriptData script;
    std::string error;
    if (bytes.empty() || !read_script({bytes.data(), bytes.size()}, script, error)) return false;
    out = {name, script.title, script.description, script.unknown14};
    return true;
}
}  // namespace

TrackList::TrackList(const std::string& game_dir) {
    for (const char* name : kCupTracks) {
        TrackInfo track;
        if (read_track(game_dir, name, track)) tracks_.push_back(track);
    }
}

std::vector<TrackInfo> game_tracks(const std::string& game_dir) {
    namespace fs = std::filesystem;
    std::vector<std::string> names;
    std::error_code ignored;
    for (const fs::directory_entry& e : fs::directory_iterator(re::ci_path(game_dir + "/Data"), ignored)) {
        std::string extension = e.path().extension().string(), name = e.path().stem().string();
        if (!same(extension, ".cs") || !std::ifstream(re::ci_path(game_dir + "/Data/" + name + ".rbx"))) continue;
        std::transform(name.begin(), name.end(), name.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        names.push_back(name);
    }
    const auto rank = [](const std::string& name) {
        const int cup = TrackList::cup_number(name);
        return cup ? cup : 9;
    };
    std::sort(names.begin(), names.end(), [&](const std::string& a, const std::string& b) {
        return rank(a) != rank(b) ? rank(a) < rank(b) : a < b;
    });
    std::vector<TrackInfo> out;
    for (const std::string& name : names) {
        TrackInfo track;
        if (read_track(game_dir, name, track)) out.push_back(track);
    }
    return out;
}

const TrackInfo* TrackList::cup(int number) const {
    if (number < 1 || number > 8) return nullptr;
    return find(kCupTracks[number - 1]);
}

const TrackInfo* TrackList::find(const std::string& name) const {
    for (const TrackInfo& t : tracks_) {
        if (same(t.name, name)) return &t;
    }
    return nullptr;
}

// 0x00430eb0
int TrackList::cup_number(const std::string& name) {
    for (int i = 0; i < 8; ++i) {
        if (same(kCupTracks[i], name)) return i + 1;
    }
    return 0;
}

}  // namespace funk
