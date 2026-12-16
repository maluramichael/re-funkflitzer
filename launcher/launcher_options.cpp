#include "launcher_options.h"

#include <windows.h>

#include <cstdio>
#include <cstdlib>

namespace funk::launcher {
namespace {

constexpr const wchar_t* kSection = L"launcher";

// Limits of the engine's ini (core/settings.cpp); the command line of the engine takes any size above 0.
constexpr long kMinSize = 320;
constexpr long kMaxSize = 16384;
constexpr float kMinZoom = 0.25f;
constexpr float kMaxZoom = 8.0f;

bool all_of_class(const std::wstring& text, const wchar_t* chars) {
    return !text.empty() && text.find_first_not_of(chars) == std::wstring::npos;
}

// The digits of a hex value, without a leading 0x; the engine reads the seed with wcstoul(.., 16).
std::wstring hex_digits(const std::wstring& text) {
    const bool prefix = text.size() > 2 && text[0] == L'0' && (text[1] == L'x' || text[1] == L'X');
    return prefix ? text.substr(2) : text;
}

// One argument as CommandLineToArgvW reads it back: quotes only when needed, backslashes in front of a quote doubled.
std::wstring quote_argument(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) return arg;
    std::wstring out = L"\"";
    std::size_t backslashes = 0;
    for (const wchar_t c : arg) {
        if (c == L'\\') {
            ++backslashes;
            continue;
        }
        if (c == L'"')
            out.append(backslashes * 2 + 1, L'\\');
        else
            out.append(backslashes, L'\\');
        out += c;
        backslashes = 0;
    }
    out.append(backslashes * 2, L'\\');  // in front of the closing quote
    return out + L'"';
}

std::wstring ini_text(const std::wstring& ini, const wchar_t* key) {
    wchar_t buf[1024] = {};
    GetPrivateProfileStringW(kSection, key, L"", buf, static_cast<DWORD>(sizeof(buf) / sizeof(buf[0])), ini.c_str());
    std::wstring value = buf;
    const std::size_t b = value.find_first_not_of(L" \t");
    const std::size_t e = value.find_last_not_of(L" \t");
    return b == std::wstring::npos ? L"" : value.substr(b, e - b + 1);
}

}  // namespace

std::wstring validate(const Options& o) {
    if (!o.laps.empty() && (!all_of_class(o.laps, L"0123456789") || o.laps.size() > 3))
        return L"Laps wants a number from 0 to 999.";
    if (!o.seed.empty()) {
        const std::wstring digits = hex_digits(o.seed);
        if (!all_of_class(digits, L"0123456789abcdefABCDEF") || digits.size() > 8)
            return L"The seed wants up to 8 hexadecimal digits.";
    }
    // without a picture -quit ends the menu at once
    if (o.quit && o.shot.empty()) return L"Close after the screenshot needs a screenshot file.";
    return L"";
}

std::vector<std::wstring> engine_args(const Options& o) {
    std::vector<std::wstring> a = {L"-menu"};
    const auto add = [&a](const wchar_t* name, const std::wstring& value) {
        a.push_back(name);
        a.push_back(value);
    };
    if (!o.game_dir.empty()) add(L"-game", o.game_dir);
    if (!o.save_dir.empty()) add(L"-save", o.save_dir);
    if (o.autopilot) a.push_back(L"-autopilot");
    if (!o.seed.empty()) add(L"-seed", o.seed);
    if (!o.record.empty()) {
        add(L"-record", o.record);
        // only the video path reads these (flow_record)
        if (!o.laps.empty()) add(L"-laps", o.laps);
        if (o.cup) a.push_back(L"-cup");
        if (o.record_music) a.push_back(L"-record-music");
    }
    if (!o.shot.empty()) add(L"-shot", o.shot);
    if (o.quit) a.push_back(L"-quit");
    if (o.background) a.push_back(L"-background");
    return a;
}

std::wstring command_line(const std::wstring& exe, const std::vector<std::wstring>& args) {
    std::wstring line = quote_argument(exe);
    for (const std::wstring& arg : args) line += L" " + quote_argument(arg);
    return line;
}

bool parse_size(const std::wstring& text, int& width, int& height) {
    const std::size_t x = text.find_first_of(L"xX");
    if (x == std::wstring::npos) return false;
    const std::wstring w = text.substr(0, x), h = text.substr(x + 1);
    // spaces around the x are fine, anything else but digits is not
    const auto number = [](const std::wstring& s, long& out) {
        const std::size_t b = s.find_first_not_of(L' '), e = s.find_last_not_of(L' ');
        if (b == std::wstring::npos) return false;
        const std::wstring digits = s.substr(b, e - b + 1);
        if (!all_of_class(digits, L"0123456789") || digits.size() > 5) return false;
        out = std::wcstol(digits.c_str(), nullptr, 10);
        return out >= kMinSize && out <= kMaxSize;
    };
    long wl = 0, hl = 0;
    if (!number(w, wl) || !number(h, hl)) return false;
    width = static_cast<int>(wl);
    height = static_cast<int>(hl);
    return true;
}

std::wstring format_size(int width, int height) {
    return std::to_wstring(width) + L"x" + std::to_wstring(height);
}

bool parse_zoom(const std::wstring& text, float& zoom) {
    if (!all_of_class(text, L"0123456789.")) return false;
    wchar_t* end = nullptr;
    const float v = std::wcstof(text.c_str(), &end);
    if (*end != L'\0' || v < kMinZoom || v > kMaxZoom) return false;
    zoom = v;
    return true;
}

std::wstring format_zoom(float zoom) {
    wchar_t text[32];
    std::swprintf(text, sizeof(text) / sizeof(text[0]), L"%g", static_cast<double>(zoom));
    return text;
}

Options load_options(const std::wstring& ini) {
    Options o;
    o.game_dir = ini_text(ini, L"game");
    o.save_dir = ini_text(ini, L"save");
    o.laps = ini_text(ini, L"laps");
    o.cup = GetPrivateProfileIntW(kSection, L"cup", 0, ini.c_str()) != 0;
    o.record_music = GetPrivateProfileIntW(kSection, L"record_music", 0, ini.c_str()) != 0;
    o.seed = ini_text(ini, L"seed");
    if (!validate(o).empty()) {  // hand-edited garbage: start from the defaults for those two
        o.laps.clear();
        o.seed.clear();
    }
    return o;
}

bool save_options(const std::wstring& ini, const Options& o) {
    bool ok = true;
    const auto put = [&](const wchar_t* key, const std::wstring& value) {
        ok = WritePrivateProfileStringW(kSection, key, value.c_str(), ini.c_str()) != FALSE && ok;
    };
    put(L"game", o.game_dir);
    put(L"save", o.save_dir);
    put(L"laps", o.laps);
    put(L"cup", o.cup ? L"1" : L"0");
    put(L"record_music", o.record_music ? L"1" : L"0");
    put(L"seed", o.seed);
    return ok;
}

}  // namespace funk::launcher
