#include "data/tbfile.h"

#include <cstring>

namespace funk {
namespace {

constexpr int kMaxDepth = 4;
constexpr std::size_t kChunkHead = 8;
constexpr std::uint32_t kContainerBit = 0x80000000u;
constexpr std::size_t kMaxImageBytes = 64u << 20;

template <class T>
T read(const std::uint8_t* p) {
    T v{};
    std::memcpy(&v, p, sizeof(v));
    return v;
}

bool is_tag(const std::uint8_t* p) {
    for (int i = 0; i < 3; ++i) {
        if (p[i] < 0x20 || p[i] > 0x7e) return false;
    }
    return p[3] == ':';
}

bool read_level(Blob data, int depth, std::vector<Chunk>& out, std::string& error) {
    std::size_t at = 0;
    while (at < data.size) {
        if (data.size - at < kChunkHead || !is_tag(data.data + at)) {
            error = "no chunk at " + std::to_string(at);
            return false;
        }
        Chunk chunk;
        chunk.tag.assign(reinterpret_cast<const char*>(data.data + at), 4);
        const auto word = read<std::uint32_t>(data.data + at + 4);
        const std::size_t size = word & ~kContainerBit;
        at += kChunkHead;
        if (size > data.size - at) {
            error = chunk.tag + " beyond the end";
            return false;
        }
        chunk.data = {data.data + at, size};
        if ((word & kContainerBit) != 0) {
            if (depth >= kMaxDepth) {
                error = "chunks nested too deep";
                return false;
            }
            if (!read_level(chunk.data, depth + 1, chunk.children, error)) return false;
        }
        at += size;
        out.push_back(std::move(chunk));
    }
    return true;
}

// Decompress 0x44b610: `count` items, a flag bit per item (set: back reference of 3 to 66 bytes, 10 bit distance;
// clear: one byte), the flags first (high bit first), then the item data.
bool unpack_items(Blob in, std::size_t unpacked, std::vector<std::uint8_t>& out, std::string& error) {
    if (in.size < 2 || in.data[0] > 2) {
        error = "bad LZ header";
        return false;
    }
    const std::size_t width = in.data[0] == 0 ? 1 : in.data[0] == 1 ? 2 : 4;  // bytes of the item count
    if (in.size < 1 + width) {
        error = "bad LZ header";
        return false;
    }
    std::size_t count = 0;
    for (std::size_t i = 0; i < width; ++i) count = (count << 8) + in.data[1 + i];
    const std::size_t flags = 1 + width;
    const std::size_t flag_bytes = (count + 7) / 8;
    if (flag_bytes > in.size - flags) {
        error = "LZ flags beyond the end";
        return false;
    }
    std::size_t data = flags + flag_bytes;
    out.clear();
    out.reserve(unpacked);
    for (std::size_t i = 0; i < count && out.size() < unpacked; ++i) {
        if ((in.data[flags + i / 8] & (0x80u >> (i % 8))) != 0) {
            if (in.size - data < 2) {
                error = "LZ data beyond the end";
                return false;
            }
            const unsigned word = (static_cast<unsigned>(in.data[data]) << 8) + in.data[data + 1];
            data += 2;
            const std::size_t length = (word & 0x3f) + 3;
            const std::size_t distance = (word >> 6) + 1;
            if (distance > out.size()) {
                error = "LZ reference before the start";
                return false;
            }
            for (std::size_t n = 0; n < length && out.size() < unpacked; ++n) out.push_back(out[out.size() - distance]);
        } else {
            if (data >= in.size) {
                error = "LZ data beyond the end";
                return false;
            }
            out.push_back(in.data[data++]);
        }
    }
    if (out.size() != unpacked) {
        error = "LZ gives " + std::to_string(out.size()) + " of " + std::to_string(unpacked) + " bytes";
        return false;
    }
    return true;
}

}  // namespace

bool read_chunks(Blob file, std::vector<Chunk>& out, std::string& error) {
    out.clear();
    return read_level(file, 0, out, error);
}

const Chunk* find_chunk(const std::vector<Chunk>& chunks, const std::string& tag) {
    for (const Chunk& c : chunks) {
        if (c.tag == tag) return &c;
    }
    return nullptr;
}

bool read_packed(Blob in, std::size_t capacity, std::vector<std::uint8_t>& out, std::size_t& used, std::string& error) {
    constexpr std::size_t kHead = 1 + 4 + 4;
    if (in.size < kHead) {
        error = "packed head beyond the end";
        return false;
    }
    const unsigned method = in.data[0] & 0x7f;
    const auto packed_plus = read<std::uint32_t>(in.data + 1);
    const auto unpacked = read<std::uint32_t>(in.data + 5);
    if ((method != 0 && method != 3) || packed_plus < 4) {
        error = "packed method " + std::to_string(method);
        return false;
    }
    const std::size_t packed = packed_plus - 4;
    if (unpacked > capacity || packed > in.size - kHead) {
        error = "packed data does not fit";
        return false;
    }
    const Blob body{in.data + kHead, packed};
    used = kHead + packed;
    if (method == 3) return unpack_items(body, unpacked, out, error);
    if (packed < unpacked) {  // the game copies what is there and leaves the rest
        error = "stored data too short";
        return false;
    }
    out.assign(body.data, body.data + unpacked);
    return true;
}

bool read_bitmap_table(Blob file, BitmapTable& out, std::string& error) {
    out = {};
    std::vector<Chunk> chunks;
    if (!read_chunks(file, chunks, error)) return false;
    const Chunk* inf = find_chunk(chunks, "INF:");
    const Chunk* bmp = find_chunk(chunks, "BMP:");
    if (inf == nullptr || bmp == nullptr || inf->data.size < 6) {
        error = "INF: or BMP: missing";
        return false;
    }
    out.version = read<std::uint16_t>(inf->data.data);
    const std::size_t count = read<std::uint16_t>(inf->data.data + 2);
    out.bits_per_pixel = read<std::uint16_t>(inf->data.data + 4);
    if (out.version != 1001 || out.bits_per_pixel != 8) {
        error = "version " + std::to_string(out.version) + " with " + std::to_string(out.bits_per_pixel) + " bits";
        return false;
    }
    if (inf->data.size != 6 + count * 8) {  // offsets, then sizes, 4 and 2 + 2 bytes per image
        error = "INF: has the wrong size";
        return false;
    }
    if (const Chunk* pal = find_chunk(chunks, "PAL:")) {
        if (!decode_palette(pal->data, out.palette, error)) return false;
        out.has_palette = true;
    }
    std::size_t at = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (bmp->data.size - at < 4) {
            error = "image " + std::to_string(i) + " beyond the end";
            return false;
        }
        IndexedImage image;
        image.width = read<std::uint16_t>(bmp->data.data + at);
        image.height = read<std::uint16_t>(bmp->data.data + at + 2);
        at += 4;
        const std::size_t pitch = (static_cast<std::size_t>(image.width) + 3) & ~static_cast<std::size_t>(3);
        const std::size_t size = pitch * image.height;
        std::vector<std::uint8_t> rows;
        std::size_t used = 0;
        if (size > kMaxImageBytes ||
            !read_packed({bmp->data.data + at, bmp->data.size - at}, size, rows, used, error)) {
            if (error.empty()) error = "image too large";
            error = "image " + std::to_string(i) + ": " + error;
            return false;
        }
        at += used;
        if (rows.size() != size) {
            error = "image " + std::to_string(i) + ": wrong size";
            return false;
        }
        image.pixels.reserve(static_cast<std::size_t>(image.width) * image.height);
        for (int y = 0; y < image.height; ++y) {
            const auto row = rows.begin() + static_cast<std::ptrdiff_t>(y * pitch);
            image.pixels.insert(image.pixels.end(), row, row + image.width);
        }
        out.images.push_back(std::move(image));
    }
    if (at != bmp->data.size) {
        error = "BMP: has bytes behind the images";
        return false;
    }
    return true;
}

bool read_riff_palette(Blob file, Palette& out, std::string& error) {
    constexpr std::size_t kHead = 12 + 8 + 4;  // RIFF, "PAL ", data chunk head, version and count
    if (file.size < kHead || std::memcmp(file.data, "RIFF", 4) != 0 || std::memcmp(file.data + 8, "PAL ", 4) != 0 ||
        std::memcmp(file.data + 12, "data", 4) != 0) {
        error = "not a RIFF palette";
        return false;
    }
    const auto data_size = read<std::uint32_t>(file.data + 16);
    const auto version = read<std::uint16_t>(file.data + 20);
    const auto count = read<std::uint16_t>(file.data + 22);
    if (version != 0x300 || count != out.size() || data_size != 4 + out.size() * 4 ||
        file.size < kHead + std::size_t{count} * 4) {
        error = "palette is not 256 entries of version 0x300";
        return false;
    }
    return decode_palette({file.data + kHead, std::size_t{count} * 4}, out, error);
}

}  // namespace funk
