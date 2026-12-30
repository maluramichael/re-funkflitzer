#pragma once
// Where the folder of the original is, and text that another program wrote in the code page of the system.
#include <functional>
#include <string>

namespace funk {

struct GameFolder {
    std::string path;
    std::string reason;  // for the log
};

// Where the folder of the original may come from; "" for what there is not.
struct FolderSources {
    std::string program_dir;  // of the running program
    std::string current_dir;
    std::string given;     // -game or -data
    std::string launcher;  // what the launcher or the setup wrote down
};

// The folder with the original game. A given folder wins, else the folder of the program if it holds Data/main.rbx,
// else the current folder if it does, else the folder the launcher remembers, else the current folder. `exists` tells
// whether a file is there.
GameFolder find_game_folder(const FolderSources& from, const std::function<bool(const std::string&)>& exists);

// funkflitzer.exe, its launcher and its tests work in UTF-8 (app/utf8.manifest, Windows 10 1903 and newer). The setup
// and older launchers write paths in the code page of the system: each line that is no UTF-8 is converted from it.
// UTF-16 files, older Windows and other systems: unchanged.
std::string utf8_from_system_ansi(const std::string& text);

}  // namespace funk
