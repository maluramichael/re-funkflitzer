#include "data/tbfont.h"

#include <algorithm>

#include "data/tbfile.h"

namespace funk {

namespace {

struct Reader {
    Blob in;
    std::size_t at = 0;
    bool bad = false;
    std::uint32_t take(int bytes) {
        if (in.size - at < static_cast<std::size_t>(bytes)) {
            bad = true;
            at = in.size;
            return 0;
        }
        std::uint32_t v = 0;
        for (int i = 0; i < bytes; ++i) v |= static_cast<std::uint32_t>(in.data[at + i]) << (8 * i);
        at += static_cast<std::size_t>(bytes);
        return v;
    }
    int signed_byte() { return static_cast<std::int8_t>(take(1)); }
    int signed_word() { return static_cast<std::int16_t>(take(2)); }
};

}  // namespace

int TbFont::text_width(const std::string& text, int length, bool kerning) const {
    if (text.empty() || length == 0) return 0;
    const std::size_t n =
        length < 0 ? text.size() : std::min<std::size_t>(text.size(), static_cast<std::size_t>(length));
    int width = 0;
    for (std::size_t i = 0; i + 1 < n; ++i) width += glyphs[static_cast<unsigned char>(text[i])].advance;
    const TbGlyph& last = glyphs[static_cast<unsigned char>(text[n - 1])];
    return width + (kerning && last.width ? last.width + last.left : last.advance);
}

int TbFont::text_height(const std::string& text, int length) const {
    int height = 0;
    const std::size_t n =
        length < 0 ? text.size() : std::min<std::size_t>(text.size(), static_cast<std::size_t>(length));
    for (std::size_t i = 0; i < n; ++i)
        height = std::max(height, glyphs[static_cast<unsigned char>(text[i])].line_height);
    return height;
}

int TbFont::line_height() const {
    int height = 0;
    for (const TbGlyph& g : glyphs) height = std::max(height, g.line_height);
    return height;
}

std::uint32_t TbFont::word(std::size_t index) const {
    if (index * 4 + 4 > bits.size()) return 0;
    const std::uint8_t* p = &bits[index * 4];
    return static_cast<std::uint32_t>(p[0]) | static_cast<std::uint32_t>(p[1]) << 8 |
           static_cast<std::uint32_t>(p[2]) << 16 | static_cast<std::uint32_t>(p[3]) << 24;
}

bool read_tbfont(Blob file, TbFont& out, std::string& error) {
    out = {};
    std::vector<Chunk> chunks;
    if (!read_chunks(file, chunks, error)) return false;
    const Chunk* tbf = find_chunk(chunks, "TBF:");
    if (tbf == nullptr) {
        error = "TBF: missing";
        return false;
    }
    Reader r{tbf->data};
    out.version = static_cast<int>(r.take(2));
    if (out.version > 1002) {
        error = "font version " + std::to_string(out.version);
        return false;
    }
    if (out.version >= 1001) {
        for (int i = 0; i < 0x1f; ++i) {
            const char c = static_cast<char>(r.take(1));
            if (c == 0) break;
            out.name += c;
        }
    }
    if (out.version >= 1002) out.flags = r.take(4);
    if (out.flags & 3) {
        error = "grey-level fonts are not read";
        return false;
    }
    for (TbGlyph& g : out.glyphs) {
        if (out.version < 1002) {
            g.offset = r.take(2);
            g.left = r.signed_byte();
            g.top = r.signed_byte();
            g.width = static_cast<int>(r.take(1));
            g.height = static_cast<int>(r.take(1));
            g.advance = static_cast<int>(r.take(1));
            g.line_height = static_cast<int>(r.take(1));
        } else {
            g.offset = r.take(4);
            g.left = r.signed_word();
            g.top = r.signed_word();
            g.width = static_cast<int>(r.take(2));
            g.height = static_cast<int>(r.take(2));
            g.advance = static_cast<int>(r.take(2));
            g.line_height = static_cast<int>(r.take(2));
        }
    }
    const std::size_t size = r.take(4);
    if (r.bad || tbf->data.size - r.at < size) {
        error = "glyph table or bits beyond the end";
        return false;
    }
    out.bits.assign(tbf->data.data + r.at, tbf->data.data + r.at + size);
    return true;
}

}  // namespace funk
