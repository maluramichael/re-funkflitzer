#include "data/tbpage.h"

#include "data/tbfile.h"

namespace funk {
namespace {

class Reader {
public:
    explicit Reader(Blob b) : b_(b) {}
    std::uint32_t u(int bytes) {
        std::uint32_t v = 0;
        if (at_ + static_cast<std::size_t>(bytes) > b_.size) {
            bad_ = true;
            at_ = b_.size;
            return 0;
        }
        for (int i = 0; i < bytes; ++i) v |= static_cast<std::uint32_t>(b_.data[at_ + i]) << (8 * i);
        at_ += static_cast<std::size_t>(bytes);
        return v;
    }
    int s16() { return static_cast<std::int16_t>(u(2)); }
    std::string cstring() {
        std::string s;
        while (at_ < b_.size && b_.data[at_] != 0) s.push_back(static_cast<char>(b_.data[at_++]));
        if (at_ < b_.size)
            ++at_;
        else
            bad_ = true;
        return s;
    }
    Blob rest() const { return {b_.data + at_, b_.size - at_}; }
    bool bad() const { return bad_; }

private:
    Blob b_;
    std::size_t at_ = 0;
    bool bad_ = false;
};

}  // namespace

// 0x00440410
bool read_page(Blob file, PageData& out, std::string& error) {
    out = {};
    std::vector<Chunk> chunks;
    if (!read_chunks(file, chunks, error)) return false;
    const Chunk* itf = find_chunk(chunks, "ITF:");
    if (itf == nullptr) {
        error = "no ITF: chunk";
        return false;
    }
    const Chunk* inf = find_chunk(itf->children, "INF:");
    if (inf == nullptr) {
        error = "no INF: chunk";
        return false;
    }
    Reader head(inf->data);
    out.version = static_cast<int>(head.u(2));
    out.anim = head.cstring();
    const int count = static_cast<int>(head.u(2));
    if (head.bad()) {
        error = "INF: too short";
        return false;
    }
    if (out.version < 2000 || out.version > 2003) {
        error = "page version " + std::to_string(out.version);
        return false;
    }
    for (const Chunk& c : itf->children) {
        if (c.tag != "BTN:") continue;
        Reader r(c.data);
        ButtonData b;
        b.type = static_cast<int>(r.u(2));
        b.id = static_cast<int>(r.u(2));
        if (out.version >= 2001) b.flags = r.u(4);
        b.pointer = r.s16();
        b.x = r.s16();
        b.y = r.s16();
        b.width = static_cast<int>(r.u(2));
        b.height = static_cast<int>(r.u(2));
        if (out.version >= 2002) b.unknown38 = static_cast<int>(r.u(2));
        b.sequence = static_cast<int>(r.u(2));
        b.origin_x = r.s16();
        b.origin_y = r.s16();
        b.state = r.s16();
        if (r.bad()) {
            error = "BTN: too short";
            return false;
        }
        b.extra = r.rest();
        out.buttons.push_back(b);
    }
    if (static_cast<int>(out.buttons.size()) != count) {
        error =
            "INF: announces " + std::to_string(count) + " controls, the file has " + std::to_string(out.buttons.size());
        return false;
    }
    return true;
}

}  // namespace funk
