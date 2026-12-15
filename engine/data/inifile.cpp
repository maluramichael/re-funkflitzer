#include "data/inifile.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace funk {
namespace {

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool blank(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

std::string trim(const std::string& s) {
    std::size_t begin = 0;
    std::size_t end = s.size();
    while (begin < end && blank(s[begin])) ++begin;
    while (end > begin && blank(s[end - 1])) --end;
    return s.substr(begin, end - begin);
}

}  // namespace

bool IniFile::parse(Blob text, std::string& error) {
    sections_.clear();
    std::size_t at = 0;
    while (at < text.size) {
        std::size_t end = at;
        while (end < text.size && text.data[end] != '\n') ++end;
        const std::string line = trim(std::string(reinterpret_cast<const char*>(text.data) + at, end - at));
        at = end + 1;
        if (line.empty() || line[0] == ';') continue;
        if (line[0] == '[') {
            const std::size_t close = line.find(']');
            if (close != std::string::npos) sections_.push_back({line.substr(1, close - 1), {}});
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos || sections_.empty()) continue;
        std::string value = trim(line.substr(equals + 1));
        if (value.size() >= 2 && (value[0] == '"' || value[0] == '\'') && value.back() == value[0])
            value = value.substr(1, value.size() - 2);
        sections_.back().entries.push_back({trim(line.substr(0, equals)), value});
    }
    if (sections_.empty()) {
        error = "no section";
        return false;
    }
    return true;
}

std::size_t IniFile::entry_count() const {
    std::size_t n = 0;
    for (const Section& s : sections_) n += s.entries.size();
    return n;
}

bool IniFile::has_section(const std::string& section) const {
    const std::string name = lower(section);
    for (const Section& s : sections_) {
        if (lower(s.name) == name) return true;
    }
    return false;
}

const std::string* IniFile::find(const std::string& section, const std::string& key) const {
    const std::string name = lower(section);
    const std::string wanted = lower(key);
    for (const Section& s : sections_) {
        if (lower(s.name) != name) continue;
        for (const Entry& e : s.entries) {
            if (lower(e.key) == wanted) return &e.value;
        }
    }
    return nullptr;
}

std::string IniFile::get_string(const std::string& section, const std::string& key, const std::string& fallback) const {
    const std::string* value = find(section, key);
    return value != nullptr ? *value : fallback;
}

int IniFile::get_int(const std::string& section, const std::string& key, int fallback) const {
    const std::string* value = find(section, key);
    if (value == nullptr) return fallback;
    // GetPrivateProfileInt: an optional minus sign and the digits up to the first other character
    std::size_t at = 0;
    const bool negative = !value->empty() && (*value)[0] == '-';
    if (negative) ++at;
    long long number = 0;
    while (at < value->size() && std::isdigit(static_cast<unsigned char>((*value)[at])) != 0) {
        number = number * 10 + ((*value)[at] - '0');
        if (number > 0xffffffffLL) break;
        ++at;
    }
    return static_cast<int>(negative ? -number : number);
}

float IniFile::get_float(const std::string& section, const std::string& key, float fallback) const {
    const std::string* value = find(section, key);
    return value != nullptr ? static_cast<float>(std::atof(value->c_str())) : fallback;
}

double IniFile::get_double(const std::string& section, const std::string& key, float fallback) const {
    const std::string* value = find(section, key);
    if (value != nullptr) return std::atof(value->c_str());
    char text[64];
    std::snprintf(text, sizeof text, "%f", static_cast<double>(fallback));  // the original goes through "%f"
    return std::atof(text);
}

}  // namespace funk
