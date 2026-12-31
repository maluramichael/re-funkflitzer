#include "data/tbanim.h"

#include <cstring>

#include "data/tbfile.h"

namespace funk {
namespace {

constexpr int kAnimVersion = 1005;  // g_animVersion, the newest the library reads
constexpr int kCommandWords[9] = {1, 1, 6, 7, 6, 2, 2, 6, 4};

// Reads little-endian values and remembers a read beyond the end.
class Reader {
public:
    explicit Reader(Blob b) : b_(b) {}
    std::uint32_t u(int bytes) {
        std::uint32_t v = 0;
        if (at_ + bytes > b_.size) {
            bad_ = true;
            at_ = b_.size;
            return 0;
        }
        for (int i = 0; i < bytes; ++i) v |= static_cast<std::uint32_t>(b_.data[at_ + i]) << (8 * i);
        at_ += bytes;
        return v;
    }
    int w16() { return static_cast<std::int16_t>(u(2)); }
    std::uint16_t u16() { return static_cast<std::uint16_t>(u(2)); }
    void skip(std::size_t n) {
        if (at_ + n > b_.size) bad_ = true;
        at_ = at_ + n > b_.size ? b_.size : at_ + n;
    }
    const std::uint8_t* here() const { return b_.data + at_; }
    std::size_t left() const { return b_.size - at_; }
    bool bad() const { return bad_; }

private:
    Blob b_;
    std::size_t at_ = 0;
    bool bad_ = false;
};

}  // namespace

int anim_command_words(unsigned command) {
    return command < 9 ? kCommandWords[command] : 0;
}

namespace {

// The command offsets are 16 bit and only grow; a smaller value means the next 64k words.
void read_frames(Reader& r, int version, std::vector<AnimFrame>& frames) {
    std::size_t base = 0;
    std::size_t previous = 0;
    for (AnimFrame& f : frames) {
        f.x = r.w16();
        f.y = r.w16();
        f.width = r.w16();
        f.height = r.w16();
        const std::size_t offset = r.u16();
        if (offset < previous) base += 0x10000;
        previous = offset;
        f.commands = offset + base;
        if (version >= 1002) r.skip(2);
    }
}

// Every command up to the stop must be known. Before version 1002 the mirror flags meant something else.
bool check_commands(AnimData& out, std::string& error) {
    for (std::size_t at = 0; at < out.words.size() && out.words[at] != kAnimStop;) {
        const int n = anim_command_words(out.words[at]);
        if (n == 0) {
            error = "unknown animation command " + std::to_string(out.words[at]);
            return false;
        }
        if (out.words[at] == kAnimImage && out.version < 1002 && at + 5 < out.words.size() && out.words[at + 5] &&
            out.words[at + 5] != 3) {
            out.words[at + 5] ^= 3;
        }
        at += static_cast<std::size_t>(n);
    }
    return true;
}

// The tables: the TAG: chunk after the animation lists them by number.
void read_tables(Blob tag, std::vector<std::string>& tables) {
    Reader t(tag);
    const int count = t.u16();
    tables.assign(1, std::string());
    for (int i = 0; i < count && !t.bad(); ++i) {
        const std::size_t id = t.u16();
        std::string name;
        while (t.left() > 0 && *t.here() != 0) {
            name.push_back(static_cast<char>(*t.here()));
            t.skip(1);
        }
        t.skip(1);
        if (tables.size() <= id) tables.resize(id + 1);
        tables[id] = name;
    }
}

}  // namespace

int AnimData::sequence_start(int id) const {
    if (id == -1) return count();
    if (sequences.empty()) return 0;
    std::size_t i = 0;
    while (sequences[i].id && sequences[i].id != id && i + 1 < sequences.size()) ++i;
    return sequences[i].start;
}

int AnimData::sequence_length(int id) const {
    if (id == -1) return count();
    if (sequences.empty()) return 0;
    std::size_t i = 0;
    while (sequences[i].id && sequences[i].id != id && i + 1 < sequences.size()) ++i;
    if (!sequences[i].id) return 0;
    if (i + 1 < sequences.size() && sequences[i + 1].id) return sequences[i + 1].start - sequences[i].start;
    return count() - sequences[i].start;
}

// 0x0043db20
bool read_anim(Blob file, AnimData& out, std::string& error) {
    out = {};
    std::vector<Chunk> chunks;
    if (!read_chunks(file, chunks, error)) return false;
    const Chunk* anm = find_chunk(chunks, "ANM:");
    if (anm == nullptr || anm->data.size < 2 || anm->data.data[0] != 'T' || anm->data.data[1] != 'B') {
        error = "no ANM: chunk of the toolbox";
        return false;
    }
    Reader r({anm->data.data + 2, anm->data.size - 2});
    out.version = r.w16();
    int map_count = r.w16();
    int frame_count = r.w16();
    int sequence_count = r.w16();
    const std::uint32_t data_size = out.version >= 1005 ? r.u(4) : r.u(2);
    if (out.version > kAnimVersion) {
        error = "animation version " + std::to_string(out.version);
        return false;
    }
    if (map_count < 0 || frame_count < 0 || sequence_count < 0) {
        error = "negative count";
        return false;
    }
    out.width = r.u16();
    out.height = r.u16();
    if (out.version >= 1002) r.skip(6);
    out.remap.resize(static_cast<std::size_t>(map_count));
    for (auto& m : out.remap) m = r.u16();
    out.frames.resize(static_cast<std::size_t>(frame_count));
    read_frames(r, out.version, out.frames);
    out.sequences.resize(static_cast<std::size_t>(sequence_count));
    for (AnimSequence& s : out.sequences) {
        s.start = r.u16();
        s.id = r.u16();
    }
    // The original keeps a closing entry with id 0 behind the sequences.
    out.sequences.push_back({0, 0});
    if (r.bad() || data_size > r.left()) {
        error = "animation data beyond the end";
        return false;
    }
    out.words.resize(data_size / 2);
    if (!out.words.empty()) std::memcpy(out.words.data(), r.here(), out.words.size() * 2);
    r.skip(data_size);
    if (!check_commands(out, error)) return false;
    if (const Chunk* tag = find_chunk(chunks, "TAG:")) read_tables(tag->data, out.tables);
    return true;
}

}  // namespace funk
