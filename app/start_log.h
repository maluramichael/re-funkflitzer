#pragma once
// The first lines of funkflitzer.log: build, system and game folder, so that a report with the log says where it
// happened. Both programs write them right after the log is opened.
#include <string>

#include "core/folders.h"
#include "re/log.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/utsname.h>
#endif

namespace funk {

inline std::string system_name() {
#ifdef _WIN32
    // GetVersionEx lies about Windows 8.1 and newer without a manifest entry; RtlGetVersion (XP and up) does not
    using GetVersion = LONG(WINAPI*)(OSVERSIONINFOW*);
    const auto get = reinterpret_cast<GetVersion>(GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlGetVersion"));
    OSVERSIONINFOW version{};
    version.dwOSVersionInfoSize = sizeof version;
    if (get == nullptr || get(&version) != 0) return "Windows";
    return "Windows " + std::to_string(version.dwMajorVersion) + "." + std::to_string(version.dwMinorVersion) +
           " build " + std::to_string(version.dwBuildNumber);
#else
    utsname name{};
    if (uname(&name) != 0) return "unknown";
    return std::string(name.sysname) + " " + name.release + " " + name.machine;
#endif
}

inline void log_start(const GameFolder& game, const DataFolder& data) {
    re::log_line("funkflitzer %s, data folder: %s (%s)", FUNKFLITZER_VERSION, data.dir.c_str(), data.reason.c_str());
    re::log_line("system: %s", system_name().c_str());
    re::log_line("game folder: %s (%s)", game.path.c_str(), game.reason.c_str());
}

}  // namespace funk
