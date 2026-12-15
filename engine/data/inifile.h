#pragma once
// Ini files (game.ini, RCRacers.ini, control1-4.ini, and the .inf files, which have the same layout). The original
// reads them through the Windows profile functions (IniFile, src/chaos/io/inifile.cpp), so this reader follows those:
// section and key names match without regard to case, blanks around key and value are dropped, a value in matching
// quotes loses them, lines starting with ';' are comments, the first entry of a name wins.
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

class IniFile {
public:
    // false if there is no section at all.
    bool parse(Blob text, std::string& error);

    bool has_section(const std::string& section) const;
    // IniFile::GetString: the value, or `fallback` if there is no such entry.
    std::string get_string(const std::string& section, const std::string& key, const std::string& fallback) const;
    // IniFile::GetInt (GetPrivateProfileInt): the leading digits of the value, `fallback` if there is no such entry.
    int get_int(const std::string& section, const std::string& key, int fallback) const;
    // IniFile::GetFloat: atof of the value, `fallback` if there is no such entry.
    float get_float(const std::string& section, const std::string& key, float fallback) const;
    // the value as atof gives it, unrounded: GetFloat of the original leaves it in an x87 register
    double get_double(const std::string& section, const std::string& key, float fallback) const;

    std::size_t section_count() const { return sections_.size(); }
    std::size_t entry_count() const;

private:
    struct Entry {
        std::string key;
        std::string value;
    };
    struct Section {
        std::string name;
        std::vector<Entry> entries;
    };

    const std::string* find(const std::string& section, const std::string& key) const;

    std::vector<Section> sections_;
};

}  // namespace funk
