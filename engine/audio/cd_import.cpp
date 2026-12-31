#include "audio/cd_import.h"
#include "core/folders.h"
#include "re/ci_path.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <sstream>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

#include "audio/music.h"

namespace funk::audio {

namespace {

constexpr std::uint32_t kChunk = 20;  // sectors per read, below the 64 KiB a drive takes in one transfer

struct FileCloser {
    void operator()(std::FILE* f) const { std::fclose(f); }
};
using File = std::unique_ptr<std::FILE, FileCloser>;

void make_folder(const std::string& path) {
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0755);
#endif
}

void put32(std::uint8_t* at, std::uint32_t value) {
    for (int i = 0; i < 4; i++) at[i] = static_cast<std::uint8_t>(value >> (8 * i));
}

// RIFF head of 16 bit stereo PCM at 44100 Hz
bool write_wav_head(std::FILE* f, std::uint32_t bytes) {
    std::uint8_t head[44] = {'R', 'I', 'F', 'F', 0,  0, 0,   0,   'W', 'A', 'V', 'E', 'f', 'm', 't',
                             ' ', 16,  0,   0,   0,  1, 0,   2,   0,   0,   0,   0,   0,   0,   0,
                             0,   0,   4,   0,   16, 0, 'd', 'a', 't', 'a', 0,   0,   0,   0};
    put32(head + 4, bytes + 36);
    put32(head + 24, 44100);
    put32(head + 28, 44100 * 4);
    put32(head + 40, bytes);
    return std::fwrite(head, 1, sizeof(head), f) == sizeof(head);
}

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// "mm:ss:ff" in sectors (75 a second), -1 if it is none
long msf(const std::string& text) {
    int minutes = 0, seconds = 0, frames = 0;
    if (std::sscanf(text.c_str(), "%d:%d:%d", &minutes, &seconds, &frames) != 3) return -1;
    if (minutes < 0 || minutes > 999 || seconds < 0 || seconds > 59 || frames < 0 || frames > 74) return -1;
    return (minutes * 60L + seconds) * 75 + frames;
}

struct Entry {
    int number = 0;
    bool audio = false;
    std::uint32_t size = 0;  // bytes per sector
    std::size_t file = 0;
    long start = -1;  // INDEX 00, else INDEX 01
    long data = -1;   // INDEX 01
};

std::uint32_t sector_size(const std::string& mode) {
    if (mode == "AUDIO") return kCdSectorBytes;
    const std::size_t slash = mode.find('/');
    const int size = slash == std::string::npos ? 0 : std::atoi(mode.c_str() + slash + 1);
    return size > 0 && size <= static_cast<int>(kCdSectorBytes) ? static_cast<std::uint32_t>(size) : 0;
}

// the files of a cue sheet and the tracks in them
struct CueSheet {
    std::vector<std::string> files;
    std::vector<bool> binary;
    std::vector<Entry> entries;
};

// FILE "name with spaces.bin" BINARY, or without quotes
void read_file_line(const std::string& line, std::istringstream& words, CueSheet& sheet) {
    const std::size_t open = line.find('"');
    const std::size_t close = line.rfind('"');
    std::string name, type;
    if (open != std::string::npos && close > open) {
        name = line.substr(open + 1, close - open - 1);
        std::istringstream(line.substr(close + 1)) >> type;
    } else {
        words >> name >> type;
    }
    sheet.files.push_back(name);
    sheet.binary.push_back(upper(type) == "BINARY");
}

bool read_track_line(const std::string& line, std::istringstream& words, CueSheet& sheet, std::string& error) {
    Entry entry;
    std::string mode;
    words >> entry.number >> mode;
    mode = upper(mode);
    entry.audio = mode == "AUDIO";
    entry.size = sector_size(mode);
    entry.file = sheet.files.size() - 1;
    if (entry.size == 0 || entry.number < 1 || entry.number > 99) {
        error = "cue sheet: unknown track line: " + line;
        return false;
    }
    sheet.entries.push_back(entry);
    return true;
}

bool read_index_line(const std::string& line, std::istringstream& words, Entry& entry, std::string& error) {
    int index = -1;
    std::string time;
    words >> index >> time;
    if (index > 1) return true;
    const long at = msf(time);
    if (at < 0) {
        error = "cue sheet: bad time: " + line;
        return false;
    }
    if (index == 0 || entry.start < 0) entry.start = at;
    if (index == 1) entry.data = at;
    return true;
}

bool read_cue(const std::string& cue, CueSheet& sheet, std::string& error) {
    std::istringstream lines(cue.compare(0, 3, "\xEF\xBB\xBF") == 0 ? cue.substr(3) : cue);
    for (std::string line; std::getline(lines, line);) {
        std::istringstream words(line);
        std::string key;
        words >> key;
        key = upper(key);
        if (key == "FILE") {
            read_file_line(line, words, sheet);
        } else if (key == "TRACK" && !sheet.files.empty()) {
            if (!read_track_line(line, words, sheet, error)) return false;
        } else if (key == "INDEX" && !sheet.entries.empty()) {
            if (!read_index_line(line, words, sheet.entries.back(), error)) return false;
        }
    }
    return true;
}

// Byte positions: sectors of a data track may be shorter than audio sectors, so they add up track by track.
std::vector<CueTrack> audio_tracks(const CueSheet& sheet,
                                   const std::function<std::uint64_t(const std::string&)>& file_size,
                                   std::string& error) {
    const std::vector<Entry>& entries = sheet.entries;
    std::vector<CueTrack> tracks;
    std::uint64_t begin = 0;  // of entries[i] with its pregap, in its file
    for (std::size_t i = 0; i < entries.size(); i++) {
        const Entry& e = entries[i];
        if (e.data < e.start || e.start < 0) {
            error = "cue sheet: track " + std::to_string(e.number) + " has no INDEX 01";
            return {};
        }
        const std::string& file = sheet.files[e.file];
        const bool first = i == 0 || entries[i - 1].file != e.file;
        if (first) begin = static_cast<std::uint64_t>(e.start) * e.size;
        const bool last = i + 1 == entries.size() || entries[i + 1].file != e.file;
        std::uint64_t end = 0;
        if (last) {
            end = file_size(file);
        } else if (entries[i + 1].start >= e.start) {
            end = begin + static_cast<std::uint64_t>(entries[i + 1].start - e.start) * e.size;
        }
        const std::uint64_t data = begin + static_cast<std::uint64_t>(e.data - e.start) * e.size;
        if (e.audio) {
            if (!sheet.binary[e.file]) {
                error = "cue sheet: " + file + " is not a BINARY file";
                return {};
            }
            if (end < data + e.size || end > file_size(file)) {
                error = "cue sheet: " + file + " is missing or too short";
                return {};
            }
            tracks.push_back({e.number, file, data, static_cast<std::uint32_t>((end - data) / e.size)});
        }
        begin = end;
    }
    if (tracks.empty()) error = "no audio tracks in this image";
    return tracks;
}

}  // namespace

bool write_cd_track(const std::string& game_dir, int track, std::uint32_t sectors, const CdSectorReader& read,
                    const CdProgress& progress, CdImport& result) {
    if (!find_music_file(game_dir, track).empty()) {
        result.kept++;
        result.done += sectors;
        return true;
    }
    const std::string folder = game_dir + "/music";
    make_folder(folder);
    char name[32];
    std::snprintf(name, sizeof(name), "/track%02d.wav", track);
    const std::string path = folder + name;
    const std::string part = path + ".part";  // the engine never takes a half copied track for a whole one
    File out(std::fopen(part.c_str(), "wb"));
    if (!out) {
        result.error = "cannot write to " + folder;
        return false;
    }
    bool ok = write_wav_head(out.get(), sectors * kCdSectorBytes);
    if (!ok) result.error = "cannot write " + path + " (disk full?)";
    std::vector<std::uint8_t> buffer(kChunk * kCdSectorBytes);
    for (std::uint32_t at = 0; ok && at < sectors; at += kChunk) {
        const std::uint32_t count = std::min(kChunk, sectors - at);
        const std::size_t bytes = static_cast<std::size_t>(count) * kCdSectorBytes;
        if (progress && !progress(track, result.total ? static_cast<double>(result.done + at) / result.total : 0.0)) {
            result.error = "stopped";
            ok = false;
        } else if (!read(at, count, buffer.data())) {
            result.error = "cannot read track " + std::to_string(track) + " (scratched disc?)";
            ok = false;
        } else if (std::fwrite(buffer.data(), 1, bytes, out.get()) != bytes) {
            result.error = "cannot write " + path + " (disk full?)";
            ok = false;
        }
    }
    if (std::fclose(out.release()) != 0 && ok) {
        result.error = "cannot write " + path + " (disk full?)";
        ok = false;
    }
    if (ok && std::rename(part.c_str(), path.c_str()) != 0) {
        result.error = "cannot write " + path;
        ok = false;
    }
    if (!ok) {
        std::remove(part.c_str());
        return false;
    }
    result.written++;
    result.done += sectors;
    return true;
}

std::vector<CueTrack> cue_audio_tracks(const std::string& cue,
                                       const std::function<std::uint64_t(const std::string&)>& file_size,
                                       std::string& error) {
    CueSheet sheet;
    if (!read_cue(cue, sheet, error)) return {};
    return audio_tracks(sheet, file_size, error);
}

CdImport import_cue(const std::string& cue_path, const std::string& game_dir, const CdProgress& progress) {
    CdImport result;
    File sheet(std::fopen(re::ci_path(cue_path).c_str(), "rb"));
    if (!sheet) {
        result.error = "cannot read " + cue_path;
        return result;
    }
    std::string cue(64 * 1024, '\0');  // a cue sheet of 99 tracks has a few KiB
    cue.resize(std::fread(&cue[0], 1, cue.size(), sheet.get()));

    const std::size_t slash = cue_path.find_last_of("/\\");
    const std::string folder = slash == std::string::npos ? "" : cue_path.substr(0, slash + 1);
    const auto full = [&folder](const std::string& name) {
        const bool absolute = name.find(':') != std::string::npos || (!name.empty() && (name[0] == '/'));
        const std::string file = utf8_from_system_ansi(name);  // a cue sheet is written in the system's code page
        return absolute ? file : folder + file;
    };
    const auto file_size = [&full](const std::string& name) -> std::uint64_t {
        File f(std::fopen(re::ci_path(full(name)).c_str(), "rb"));
        if (!f || std::fseek(f.get(), 0, SEEK_END) != 0) return 0;
        const long size = std::ftell(f.get());  // a CD image stays far below 2 GiB
        return size > 0 ? static_cast<std::uint64_t>(size) : 0;
    };
    const std::vector<CueTrack> tracks = cue_audio_tracks(cue, file_size, result.error);
    for (const CueTrack& track : tracks) result.total += track.sectors;
    for (const CueTrack& track : tracks) {
        File image(std::fopen(re::ci_path(full(track.file)).c_str(), "rb"));
        const auto read = [&](std::uint32_t first, std::uint32_t count, std::uint8_t* out) {
            const std::uint64_t at = track.offset + static_cast<std::uint64_t>(first) * kCdSectorBytes;
            const std::size_t bytes = static_cast<std::size_t>(count) * kCdSectorBytes;
            return image && std::fseek(image.get(), static_cast<long>(at), SEEK_SET) == 0 &&
                   std::fread(out, 1, bytes, image.get()) == bytes;
        };
        if (!write_cd_track(game_dir, track.number, track.sectors, read, progress, result)) break;
    }
    return result;
}

}  // namespace funk::audio
