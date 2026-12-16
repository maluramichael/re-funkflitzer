#include "game_check.h"

#include <windows.h>

namespace funk::setup {
namespace {

const wchar_t* const kRequired[] = {L"RCRacers.exe", L"RCRacers.tbv", L"Data\\main.rbx"};

bool is_full_path(const std::wstring& p) {
    const bool drive = p.size() >= 3 && p[1] == L':' && (p[2] == L'\\' || p[2] == L'/') &&
                       ((p[0] >= L'A' && p[0] <= L'Z') || (p[0] >= L'a' && p[0] <= L'z'));
    return drive || p.compare(0, 2, L"\\\\") == 0;
}

bool non_empty_file(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA data = {};
    return GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) &&
           !(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (data.nFileSizeHigh || data.nFileSizeLow);
}

}  // namespace

GameCheck check_game_dir(const std::wstring& dir) {
    GameCheck c;
    if (dir.empty()) {
        c.problem = L"Choose the folder where Funk-Flitzer is installed.";
    } else if (!is_full_path(dir)) {
        c.problem = L"Enter the full path of the folder (for example C:\\Games\\Funk-Flitzer).";
    } else {
        std::wstring base = dir;
        while (base.size() > 3 && (base.back() == L'\\' || base.back() == L'/')) base.pop_back();
        for (const wchar_t* name : kRequired) {
            if (non_empty_file(base + L"\\" + name)) continue;
            c.problem = std::wstring(L"No game in this folder: ") + name +
                        L" is missing or empty. Choose the folder with RCRacers.exe and Data.";
            return c;
        }
        c.ok = true;
    }
    return c;
}

}  // namespace funk::setup
