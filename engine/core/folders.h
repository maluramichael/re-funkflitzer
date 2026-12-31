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

// Info::id of the launcher, so launcher and game mean the same user folder.
inline constexpr char kAppId[] = "funkflitzer";

// Where funkflitzer.ini, save/ and the log are: beside the program, else (no write rights, or a Mac .app, which an
// update replaces) in the user folder. Every path is UTF-8.
struct DataFolder {
    std::string dir;     // save/ and the other new files
    std::string ini;     // funkflitzer.ini, read and written here
    std::string log;     // funkflitzer.log; on the Mac where the Mac keeps logs
    std::string reason;  // for the log
};

// Creates the user folder when it is chosen, with a copy of the ini beside the program if it has none yet (the setup
// and a packager write the game folder there).
DataFolder data_folder(std::string program_dir);

// funkflitzer.exe, its launcher and its tests work in UTF-8 (app/utf8.manifest, Windows 10 1903 and newer). The setup
// and older launchers write paths in the code page of the system: each line that is no UTF-8 is converted from it.
// UTF-16 files, older Windows and other systems: unchanged.
std::string utf8_from_system_ansi(const std::string& text);

#ifdef _WIN32
std::string utf8_from_wide(const wchar_t* text);
// Into the code page of the system, for the functions the engine opens files with.
std::string ansi_from_utf8(const std::string& text);
#endif

}  // namespace funk
