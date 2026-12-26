#pragma once
// The tracks the menus offer (TrackList, src/menus/tracklist.cpp): the eight tracks of the cups, their titles and
// descriptions from the track scripts in Data/.
#include <string>
#include <vector>

namespace funk {

struct TrackInfo {
    std::string name;  // upper case, e.g. "FROGPOND" (ScriptInfo::m_name)
    std::string title;
    std::string description;
    int difficulty = 0;  // 0 easy to 3 hell (ScriptInfo::m_unk0xf4)
};

class TrackList {
public:
    // Reads Data/<name>.cs of the eight tracks; one that cannot be read is left out of the list.
    explicit TrackList(const std::string& game_dir);

    // GetCupName (0x430ef0) and TrackList::Find: the track of cup 1 to 8, or nullptr.
    const TrackInfo* cup(int number) const;
    const TrackInfo* find(const std::string& name) const;
    const std::vector<TrackInfo>& all() const { return tracks_; }

    // GetTrackNumber, 0x430eb0: 1 to 8 for the cup tracks, 0 for others.
    static int cup_number(const std::string& name);

private:
    std::vector<TrackInfo> tracks_;  // in the order of the cups
};

// Every track the game folder has, a Data/<name>.cs with its <name>.rbx: the eight of the cups in their order, then
// any other by name.
std::vector<TrackInfo> game_tracks(const std::string& game_dir);

}  // namespace funk
