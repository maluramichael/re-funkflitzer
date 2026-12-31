// Every file of the installation, read with its reader: the loose files, and every entry of the archives (.rbx) and of
// the volume (.tbv). The counts per type are printed. The test fails if a file cannot be read, except for the ones
// named in kKnownFailures.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>

#include "data/bitmap.h"
#include "data/depth.h"
#include "data/font.h"
#include "data/grid.h"
#include "data/inifile.h"
#include "data/model.h"
#include "data/playerfile.h"
#include "data/resblock.h"
#include "data/script.h"
#include "data/tbfile.h"
#include "data/volume.h"
#include "data/wave.h"
#include "re/test.h"

using re::test::check;

namespace {

namespace fs = std::filesystem;

// Files that have no reader on purpose, with the reason. Matched by the path below the game folder.
const std::map<std::string, std::string> kNotRead = {
    {"RCRacers.exe", "the program, no data format"},
    {"RCRacers.orig.exe.bak", "a backup of the program"},
    {"RCRacers_orig.exe", "an unchanged copy of the program, the reference of the simulation checks"},
    {"RCRacers.pdb", "debug symbols of the program"},
    {"EULA.txt", "licence text"},
    {"Readme.txt", "text for people"},
    {"Uninst.isu", "script of the uninstaller"},
    {"Intro.avi", "the intro film, no reader yet"},
};

// What our programs put next to the data when they are installed there. None of it has to exist.
const std::map<std::string, std::string> kOurFiles = {
    {"funkflitzer", "the engine on the Mac"},
    {"funkflitzer.exe", "the engine on Windows"},
    {"funkflitzer-launcher", "the launcher on the Mac"},
    {"funkflitzer-launcher.exe", "the launcher on Windows"},
    {"re-funkflitzer-launcher", "the launcher on the Mac since 0.4"},
    {"re-funkflitzer-launcher.exe", "the launcher on Windows since 0.4"},
    {"funkflitzer.log", "log of the engine"},
    {"funkflitzer-launcher.log", "log of the launcher"},
    {".re-commit", "the commit the installed programs were built from"},
};

// Not-read files that only one kind of copy has: the installer writes the texts and its script, the CD holds the film.
const std::set<std::string> kOptional = {"EULA.txt", "Readme.txt", "Uninst.isu", "Intro.avi"};

// Files or entries that fail and are known to: path (entries as archive/NAME) and the reason. The goal is an empty
// list.
const std::map<std::string, std::string> kKnownFailures = {};

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string extension(const std::string& name) {
    const std::size_t dot = name.rfind('.');
    return dot == std::string::npos ? "" : lower(name.substr(dot));
}

struct Count {
    int read = 0;
    int failed = 0;
    int known = 0;
};

struct Report {
    std::map<std::string, Count> counts;
    std::vector<std::string> failures;
    std::map<std::string, std::string> not_read;
    std::set<std::string> known_seen;

    void ok(const std::string& type) { ++counts[type].read; }
    void fail(const std::string& type, const std::string& what, const std::string& why) {
        if (kKnownFailures.count(what) != 0) {
            ++counts[type].known;
            known_seen.insert(what);
            return;
        }
        ++counts[type].failed;
        failures.push_back(what + ": " + why);
    }
};

// Reads every frame of a bitmap set or depth image.
template <class Frame, class Decode>
bool read_frames(funk::Blob blob, Decode decode, std::string& error) {
    const int frames = funk::frame_count(blob);
    if (frames < 0) {
        error = "no header";
        return false;
    }
    for (int i = 0; i < frames; ++i) {
        Frame frame;
        if (!decode(blob, i, frame, error)) {
            error = "frame " + std::to_string(i) + ": " + error;
            return false;
        }
    }
    return true;
}

// Reads one file's bytes with the reader of its type. false and an error if it cannot; `known` is false for types that
// have no reader.
bool read_data(const std::string& type, funk::Blob blob, bool& known, std::string& error) {
    known = true;
    if (type == ".bmx") return read_frames<funk::IndexedImage>(blob, funk::decode_frame, error);
    if (type == ".zbx") return read_frames<funk::DepthFrame>(blob, funk::decode_depth_frame, error);
    if (type == ".plx") {
        funk::Palette palette{};
        return funk::decode_palette(blob, palette, error);
    }
    if (type == ".mod") {
        funk::Model model;
        return funk::read_model(blob, model, error);
    }
    if (type == ".grd") {
        funk::TrackGrid grid;
        return funk::read_grid(blob, grid, error);
    }
    if (type == ".fnx") {
        funk::BitmapFont font;
        return funk::read_font(blob, font, error);
    }
    if (type == ".wav") {
        funk::Wave wave;
        if (!funk::read_wave(blob, wave, error)) return false;
        if (wave.frames() == 0) error = "no samples";
        return wave.frames() > 0;
    }
    if (type == ".tbb") {
        funk::BitmapTable table;
        return funk::read_bitmap_table(blob, table, error);
    }
    if (type == ".pal") {
        funk::Palette palette{};
        return funk::read_riff_palette(blob, palette, error);
    }
    if (type == ".tbi" || type == ".tba" || type == ".anm" || type == ".tbf") {  // chunk structure only
        std::vector<funk::Chunk> chunks;
        return funk::read_chunks(blob, chunks, error);
    }
    if (type == ".cs") {
        funk::ScriptData script;
        return funk::read_script(blob, script, error);
    }
    if (type == ".ini" || type == ".inf") {
        funk::IniFile ini;
        return ini.parse(blob, error);
    }
    if (type == ".dat") {
        funk::PlayerFile player;
        return funk::read_player_file(blob, player, error);
    }
    known = false;
    error = "no reader for " + type;
    return false;
}

void read_entry(Report& report, const std::string& container, const std::string& name, funk::Blob blob) {
    const std::string type = extension(name);
    bool known = false;
    std::string error;
    if (read_data(type, blob, known, error)) {
        report.ok(type);
    } else {
        report.fail(known ? type : "no reader", container + "/" + name, error);
    }
}

std::vector<std::uint8_t> slurp(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

}  // namespace

RE_TEST_DATA(every_file_of_the_installation) {
    Report report;
    for (const auto& item : fs::recursive_directory_iterator(game_dir)) {
        if (!item.is_regular_file()) continue;
        const std::string path = item.path().generic_string();
        const std::string rel = fs::relative(item.path(), game_dir).generic_string();
        const std::string type = extension(rel);
        if (kNotRead.count(rel) != 0) {
            report.not_read[rel] = kNotRead.at(rel);
        } else if (kOurFiles.count(rel) != 0) {
            report.not_read[rel] = kOurFiles.at(rel);
        } else if (type == ".rbx") {
            funk::ResBlock block;
            if (!block.load(path)) {
                report.fail(type, rel, block.error());
                continue;
            }
            report.ok(type);
            for (std::size_t i = 0; i < block.count(); ++i) read_entry(report, rel, block.name(i), block.data(i));
        } else if (type == ".tbv") {
            funk::Volume volume;
            if (!volume.load(path)) {
                report.fail(type, rel, volume.error());
                continue;
            }
            report.ok(type);
            for (std::size_t i = 0; i < volume.count(); ++i) read_entry(report, rel, volume.name(i), volume.data(i));
        } else {
            const auto bytes = slurp(item.path());
            bool known = false;
            std::string error;
            if (read_data(type, {bytes.data(), bytes.size()}, known, error))
                report.ok(type);
            else
                report.fail(known ? type : "no reader", rel, error);
        }
    }
    int files = 0;
    for (const auto& [type, count] : report.counts) {
        std::printf("%-10s read %5d  failed %d  known failures %d\n", type.c_str(), count.read, count.failed,
                    count.known);
        files += count.read;
    }
    for (const auto& [path, why] : report.not_read) std::printf("not read: %s (%s)\n", path.c_str(), why.c_str());
    for (std::size_t i = 0; i < report.failures.size() && i < 20; ++i)
        std::printf("FAILED %s\n", report.failures[i].c_str());
    std::printf("%d files and entries read, %zu not read on purpose, %zu known failures\n", files,
                report.not_read.size(), report.known_seen.size());
    check(report.failures.empty(), std::to_string(report.failures.size()) + " files could not be read");
    for (const auto& [path, why] : kKnownFailures)
        check(report.known_seen.count(path) != 0,
              "known failure " + path + " still happens (else remove it from the list)");
    for (const auto& [path, why] : kNotRead) {
#ifndef _WIN32
        // the Mac install has the game data only, not the Windows program, its symbols, backup and uninstaller
        const std::string kind = extension(path);
        if (kind == ".exe" || kind == ".pdb" || kind == ".bak" || kind == ".isu") continue;
#endif
        if (kOptional.count(path) == 0)
            check(report.not_read.count(path) != 0, "not-read file " + path + " exists in the installation");
    }
}
