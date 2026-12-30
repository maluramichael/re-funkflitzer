#include "core/folders.h"

#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

namespace funk {

GameFolder find_game_folder(const FolderSources& from, const std::function<bool(const std::string&)>& exists) {
    if (!from.given.empty()) return {from.given, "given on the command line"};
    const auto holds_game = [&exists](const std::string& dir) {
        if (dir.empty()) return false;
        const bool separated = dir.back() == '/' || dir.back() == '\\';
        return exists(dir + (separated ? "" : "/") + "Data/main.rbx");
    };
    if (holds_game(from.program_dir)) return {from.program_dir, "beside the program"};
    if (holds_game(from.current_dir)) return {from.current_dir, "the current folder"};
    if (!from.launcher.empty()) return {from.launcher, "from the launcher or its default"};
    return {from.current_dir, "no game data found, the current folder"};
}

#ifdef _WIN32
namespace {

std::wstring widen(const std::string& text, UINT code_page, DWORD flags) {
    const int size = static_cast<int>(text.size());
    std::wstring wide(static_cast<std::size_t>(MultiByteToWideChar(code_page, flags, text.data(), size, nullptr, 0)),
                      0);
    if (!wide.empty())
        MultiByteToWideChar(code_page, flags, text.data(), size, &wide[0], static_cast<int>(wide.size()));
    return wide;
}

std::string line_from_code_page(const std::string& line, UINT code_page) {
    if (line.empty() || !widen(line, CP_UTF8, MB_ERR_INVALID_CHARS).empty()) return line;
    const std::wstring wide = widen(line, code_page, 0);
    const int size = static_cast<int>(wide.size());
    std::string utf8(
        static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, wide.data(), size, nullptr, 0, nullptr, nullptr)), 0);
    if (!utf8.empty())
        WideCharToMultiByte(CP_UTF8, 0, wide.data(), size, &utf8[0], static_cast<int>(utf8.size()), nullptr, nullptr);
    return utf8;
}

}  // namespace
#endif

std::string utf8_from_system_ansi(const std::string& text) {
#ifdef _WIN32
    if (GetACP() != CP_UTF8 || text.compare(0, 2, "\xFF\xFE") == 0) return text;
    UINT code_page = 0;  // of the system, not of this process
    if (!GetLocaleInfoW(LOCALE_SYSTEM_DEFAULT, LOCALE_IDEFAULTANSICODEPAGE | LOCALE_RETURN_NUMBER,
                        reinterpret_cast<LPWSTR>(&code_page), sizeof code_page / sizeof(WCHAR)))
        return text;
    std::string out;
    for (std::size_t from = 0; from < text.size();) {
        const std::size_t end = std::min(text.find('\n', from), text.size());
        out += line_from_code_page(text.substr(from, end - from), code_page);
        if (end < text.size()) out += '\n';
        from = end + 1;
    }
    return out;
#else
    return text;
#endif
}

}  // namespace funk
