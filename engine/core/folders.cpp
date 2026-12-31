#include "core/folders.h"

#include <algorithm>
#include <cstdlib>

#include "re/file.h"
#include "re/user_dir.h"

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

DataFolder data_folder(std::string program_dir) {
    while (program_dir.size() > 1 && (program_dir.back() == '/' || program_dir.back() == '\\')) program_dir.pop_back();
    const std::string user = re::user_dir(kAppId);
    const bool bundle = program_dir.find(".app/Contents/MacOS") != std::string::npos;
    const bool writable = !bundle && re::dir_writable(program_dir);
    DataFolder out;
    out.dir = re::choose_data_dir(program_dir, user, writable);
    if (writable) {
        out.ini = re::data_file(kAppId, program_dir, "funkflitzer.ini");
        out.reason = "beside the program, which can be written";
    } else {
        re::make_dirs(out.dir);
        out.ini = re::join_path(out.dir, "funkflitzer.ini");
        const std::string beside = re::join_path(program_dir, "funkflitzer.ini");
        constexpr bool kOverwrite = false;
        if (!re::file_exists(out.ini) && re::file_exists(beside)) re::copy_file(beside, out.ini, kOverwrite);
        out.reason = bundle ? "the user folder, an .app stays as it is"
                            : "the user folder, the program folder cannot be written";
    }
    out.log = re::join_path(out.dir, "funkflitzer.log");
#ifdef __APPLE__
    const char* home = std::getenv("HOME");
    out.log = std::string(home ? home : ".") + "/Library/Logs/funkflitzer.log";
#endif
    return out;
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

std::string narrow(const std::wstring& wide, UINT code_page) {
    const int size = static_cast<int>(wide.size());
    std::string out(
        static_cast<std::size_t>(WideCharToMultiByte(code_page, 0, wide.data(), size, nullptr, 0, nullptr, nullptr)),
        0);
    if (!out.empty())
        WideCharToMultiByte(code_page, 0, wide.data(), size, &out[0], static_cast<int>(out.size()), nullptr, nullptr);
    return out;
}

std::string line_from_code_page(const std::string& line, UINT code_page) {
    if (line.empty() || !widen(line, CP_UTF8, MB_ERR_INVALID_CHARS).empty()) return line;
    return narrow(widen(line, code_page, 0), CP_UTF8);
}

}  // namespace

std::string utf8_from_wide(const wchar_t* text) {
    return narrow(text, CP_UTF8);
}

std::string ansi_from_utf8(const std::string& text) {
    return narrow(widen(text, CP_UTF8, 0), CP_ACP);
}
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
