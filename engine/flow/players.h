#pragma once
// The players of the menus: who sits at which seat (the [Player] section of the original's RCRacers.ini) and their
// saved files (player/<name>.dat). Players are read from the game folder; new and changed ones are written to the save
// folder only, so the game's own files stay as they are.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "data/playerfile.h"

namespace funk {

class PlayerBook {
public:
    // `game_dir` holds player/*.dat and RCRacers.ini, `save_dir` is where saving goes (empty: nothing is written).
    PlayerBook(std::string game_dir, std::string save_dir);

    // Profile::SetDefaultName (0x42e1b0)
    static std::string default_name(int seat);
    // Profile::Load (0x42e5e0): the player at the seat `seat` (1 or 2); without a file a new one of that name, which is
    // empty if the seat has none.
    PlayerFile load(int seat) const;
    // Profile::Read (0x42e270): the file of `name`, or a new player of that name.
    PlayerFile read(const std::string& name) const;
    // Profile::IsNameUsed (0x42e6e0): another seat below `seat` has a name that makes the same file.
    bool name_used(int seat, const std::string& name) const;
    // Profile::Register (0x42e790): trims the name, takes the default one if it is empty and sets the seat to it.
    // false if the name is used by a seat below.
    bool register_player(int seat, PlayerFile& player);
    // Profile::Save (0x42e630): the player is kept for this run; false if there is no save folder or it cannot be
    // written.
    bool save(const PlayerFile& player) const;
    // DeletePlayer (0x42e260): the file of `name` in the save folder goes. A file of the game folder stays, the engine
    // never writes there; false if one is left.
    bool remove(const std::string& name) const;
    // The names of the files in player/, sorted as the file system has them.
    std::vector<std::string> names() const;

private:
    std::string game_dir_;
    std::string save_dir_;
    std::map<int, std::string> seats_;
    mutable std::map<std::string, PlayerFile> saved_;  // what save() was given, so a run without a save folder keeps it
};

}  // namespace funk
