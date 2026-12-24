#include "re/ci_path.h"
#include "flow/tracks.h"

#include <algorithm>
#include <cctype>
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
}  // namespace

TrackList::TrackList(const std::string& game_dir) {
    for (const char* name : kCupTracks) {
        std::string lower = name;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::ifstream in(re::ci_path(game_dir + "/Data/" + lower + ".cs"), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        ScriptData script;
        std::string error;
        if (bytes.empty() || !read_script({bytes.data(), bytes.size()}, script, error)) continue;
        tracks_.push_back({name, script.title, script.description, script.unknown14});
    }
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
