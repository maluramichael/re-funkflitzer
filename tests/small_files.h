#pragma once
// The smallest valid file of each format, built in memory: what test_broken_files.cpp damages without game data.
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace funk::test {

using Bytes = std::vector<std::uint8_t>;

// Appends little-endian values.
class Writer {
public:
    Writer& u8(std::initializer_list<int> values) {
        for (const int v : values) bytes.push_back(static_cast<std::uint8_t>(v));
        return *this;
    }
    Writer& u16(std::initializer_list<int> values) {
        for (const int v : values) u8({v & 0xff, (v >> 8) & 0xff});
        return *this;
    }
    Writer& u32(std::initializer_list<std::uint32_t> values) {
        for (const std::uint32_t v : values) u16({static_cast<int>(v & 0xffff), static_cast<int>(v >> 16)});
        return *this;
    }
    Writer& f32(std::initializer_list<float> values) {
        for (const float v : values) {
            std::uint32_t bits = 0;
            std::memcpy(&bits, &v, sizeof bits);
            u32({bits});
        }
        return *this;
    }
    // `width` bytes: the text, then zeros
    Writer& text(const std::string& s, std::size_t width) {
        for (std::size_t i = 0; i < width; ++i) bytes.push_back(i < s.size() ? static_cast<std::uint8_t>(s[i]) : 0);
        return *this;
    }
    Writer& add(const Bytes& b) {
        bytes.insert(bytes.end(), b.begin(), b.end());
        return *this;
    }
    Writer& zeros(std::size_t count) {
        bytes.resize(bytes.size() + count);
        return *this;
    }

    Bytes bytes;
};

inline std::uint32_t size32(const Bytes& b) {
    return static_cast<std::uint32_t>(b.size());
}

// Tag, size and data: a chunk of the TB library or of a RIFF file.
inline Bytes chunk(const char* tag, const Bytes& data, bool container = false) {
    return Writer().text(tag, 4).u32({size32(data) | (container ? 0x80000000u : 0)}).add(data).bytes;
}

// LZO: up to 238 literals, then the end mark
inline Bytes lzo_literals(const Bytes& plain) {
    return Writer().u8({17 + static_cast<int>(plain.size())}).add(plain).u8({0x11, 0, 0}).bytes;
}

// .rbx
inline Bytes small_resblock(const std::vector<std::pair<std::string, Bytes>>& entries) {
    Writer w;
    w.u32({0x0ba99a9e, static_cast<std::uint32_t>(entries.size())});
    std::size_t at = 8 + entries.size() * 16;
    for (const auto& [name, data] : entries) {
        w.text(name, 12).u32({static_cast<std::uint32_t>(at)});
        at += 4 + data.size();
    }
    for (const auto& [name, data] : entries) w.u32({size32(data)}).add(data);
    return w.bytes;
}

// .tbv with one entry
inline Bytes small_volume() {
    Writer w;
    w.text("TBVolume", 9).u16({2000, 1}).u8({0, 1, 2, 3}).zeros(0x18);
    w.u32({0, 9 + 4 + 4 + 0x18 + 8}).text("A.PAL", 0x18).u32({4, 0});
    return w.bytes;
}

// .bmx or .zbx: one frame of 4 x 2 pixels, `data` stored as `packing` says
inline Bytes small_frames(int packing, const Bytes& data) {
    return Writer().u32({1, 4, 2, 0x10}).u16({0, 0, 4, 2, 0, packing}).add(data).bytes;
}
inline Bytes packed_frame_data(const Bytes& plain) {
    const Bytes packed = lzo_literals(plain);
    return Writer().u32({size32(packed), size32(plain)}).add(packed).bytes;
}

// .mod: part 0 and part 1 share one part with a textured triangle, a key frame and a frame mesh
inline Bytes small_model() {
    constexpr std::uint32_t kPart = 0x30, kFaces = 0x84, kTextures = 0x9c, kVertices = 0xa4, kKeys = 0xc8,
                            kFrames = 0x104;
    Writer w;
    w.u32({0xbaaabaaa, 0x70}).zeros(7 * 4).u32({1, kPart, kPart});
    w.u32({kFaces, 1, kTextures, 0, kVertices, 3, kKeys, 1, kFrames, 1});
    w.f32({-1, -2, -3, 1, 2, 3, 0, 0, 0}).u32({0}).text("tp_01", kFaces - kPart - 0x50);
    w.u16({0, 0, 2, 1}).f32({0, 0, 1}).u32({0});
    w.u8({0, 0, 1, 2, 3, 4, 5, 6});
    w.f32({0, 0, 0, 1, 0, 0, 0, 1, 0});
    w.f32({0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0});
    w.u32({kFaces, 1, kTextures, 0, kVertices, 3});
    return w.bytes;
}

// .grd of 4 x 4 cells
inline Bytes small_grid() {
    Writer w;
    w.u32({0xbacabaca, 0x64}).f32({0, 0, 0, 1}).u32({2, 4, 4, 16}).zeros(16);
    for (int i = 0; i < 16; ++i) w.u16({i * 256});
    return w.bytes;
}

// .fnx with the characters A and B, 8 x 2 pixels
inline Bytes small_font() {
    Writer w;
    w.u32({0x3a584e46, 1, 1, 2, 0, 'A', 2, 0x28, 0x30, 0x130}).u32({0, 2});
    for (int i = 0; i < 256; ++i) w.u8({i == 'A' || i == 'B' ? 8 : 0});
    return w.u8({0xff, 0x81, 0x81, 0xff}).bytes;
}

// .cs: `code` and `expressions` as words, two entries in every table of objects
inline Bytes small_script(const std::vector<int>& code, const std::vector<int>& expressions) {
    const auto words = [](const std::vector<int>& values) {
        Writer w;
        for (const int v : values) w.u16({v});
        return w.bytes;
    };
    // the objects are numbered from 1, so each table has an unused entry in front; counts of 2 behind the tables
    const Bytes count = Writer().u32({2}).bytes;
    const Bytes tables[21] = {Bytes(16),
                              Bytes(3 * 0x2c),
                              Bytes(3 * 0x60),
                              Bytes(3 * 0x24),
                              Bytes(4),
                              Bytes(3 * 0x30),
                              Bytes(3 * 0x1c),
                              Writer().u32({0, 2}).bytes,  // a collection of two members
                              Bytes(4),
                              count,
                              count,
                              count,
                              Bytes(4),
                              count,
                              count,
                              Bytes(4),
                              words(code),
                              words(code),
                              words(expressions),
                              Writer().text("Title", 6).text("Words", 6).bytes,
                              Writer().u32({1, 2}).bytes};
    Writer w;
    w.u32({0xacacacac, 0x27, 1, 0, 6, 0});
    std::uint32_t at = 21 * 4;
    for (const Bytes& table : tables) {
        w.u32({at});
        at += size32(table);
    }
    for (const Bytes& table : tables) w.add(table);
    return w.bytes;
}

// .tbb with one image of 3 x 2 pixels, rows padded to 4 bytes
inline Bytes small_bitmap_table() {
    const Bytes rows = {1, 2, 3, 0, 4, 5, 6, 0};
    return Writer()
        .add(chunk("INF:", Writer().u16({1001, 1, 8}).zeros(8).bytes))
        .add(chunk("PAL:", Bytes(1024)))
        .add(chunk("BMP:", Writer().u16({3, 2}).u8({0}).u32({size32(rows) + 4, size32(rows)}).add(rows).bytes))
        .bytes;
}

// .tba: one frame with an image, a rectangle and a line
inline Bytes small_anim() {
    const Bytes words = Writer().u16({2, 1, 0, 0, 0, 0, 3, 1, 1, 4, 4, 9, 0x8007, 4, 0, 0, 5, 5, 3, 0, 1}).bytes;
    Writer w;
    w.text("TB", 2).u16({1005, 0, 1, 1}).u32({size32(words)}).u16({8, 8}).zeros(6);
    w.u16({0, 0, 8, 8, 0, 0}).u16({0, 1}).add(words);
    return Writer().add(chunk("ANM:", w.bytes)).add(chunk("TAG:", Writer().u16({1, 1}).text("a.tbb", 6).bytes)).bytes;
}

// .tbf: every character 8 x 1 pixels
inline Bytes small_tbfont() {
    Writer w;
    w.u16({1002}).text("Test", 5).u32({0});
    for (int i = 0; i < 256; ++i) w.u32({0}).u16({0, 0, 8, 1, 9, 2});
    return chunk("TBF:", w.u32({4, 0xff}).bytes);
}

// .tbi with one push button
inline Bytes small_page() {
    const Bytes button = Writer().u16({1, 7}).u32({0}).u16({0, 1, 2, 30, 10, 0, 1, 0, 0, 0}).bytes;
    return chunk("ITF:",
                 Writer()
                     .add(chunk("INF:", Writer().u16({2003}).text("a.tba", 6).u16({1}).bytes))
                     .add(chunk("BTN:", button))
                     .bytes,
                 true);
}

// .pal, RIFF
inline Bytes small_palette() {
    return Writer()
        .text("RIFF", 4)
        .u32({4 + 8 + 4 + 1024})
        .text("PAL data", 8)
        .u32({4 + 1024})
        .u16({0x300, 256})
        .zeros(1024)
        .bytes;
}

// .wav: PCM ("RIFF") or packed ("TBW1"), 16 bit mono
inline Bytes small_wave(const char* tag) {
    Writer w;
    w.text(tag, 4).u32({36 + 16}).text("WAVEfmt ", 8).u32({16}).u16({1, 1}).u32({22050, 44100}).u16({2, 16});
    return w.text("data", 4).u32({16}).u8({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}).bytes;
}

// .avi: 8 x 4 pixels Cinepak, one frame, stereo sound
inline Bytes small_film() {
    const auto be16 = [](int v) { return Writer().u8({v >> 8, v & 0xff}).bytes; };
    const auto list = [](const char* kind, const Bytes& body) {
        return chunk("LIST", Writer().text(kind, 4).add(body).bytes);
    };
    const auto stream = [](const char* type, const char* handler) {
        return chunk("strh", Writer().text(type, 4).text(handler, 4).zeros(12).u32({1, 15}).zeros(28).bytes);
    };
    const Bytes vectors = Writer().u8({0x32, 0}).add(be16(4 + 2)).u8({0, 0}).bytes;
    const Bytes book = Writer().u8({0x22, 0}).add(be16(4 + 6)).u8({10, 20, 30, 40, 5, 250}).bytes;
    const Bytes strip = Writer()
                            .u8({0x10, 0})
                            .add(be16(static_cast<int>(12 + book.size() + vectors.size())))
                            .zeros(4)
                            .add(be16(4))
                            .add(be16(8))
                            .add(book)
                            .add(vectors)
                            .bytes;
    const Bytes frame = Writer().u8({0, 0, 0, 0}).add(be16(8)).add(be16(4)).add(be16(1)).add(strip).bytes;
    const Bytes video = Writer().u32({40, 8, 4}).u16({1, 24}).text("cvid", 4).zeros(20).bytes;
    const Bytes sound = Writer().u16({1, 2}).u32({8000, 32000}).u16({4, 16}).bytes;
    const Bytes header = Writer()
                             .add(list("strl", Writer().add(stream("vids", "cvid")).add(chunk("strf", video)).bytes))
                             .add(list("strl", Writer().add(stream("auds", "")).add(chunk("strf", sound)).bytes))
                             .bytes;
    const Bytes movie = Writer().add(chunk("00dc", frame)).add(chunk("01wb", Bytes(8))).bytes;
    return chunk("RIFF", Writer().text("AVI ", 4).add(list("hdrl", header)).add(list("movi", movie)).bytes);
}

}  // namespace funk::test
