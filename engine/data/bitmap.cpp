#include "data/bitmap.h"

#include <cstring>

#include "data/lzo.h"

namespace funk {
namespace {

constexpr std::size_t kSetHeader = 0x0c;  // count, width, height
constexpr std::size_t kFrameHeader = 0x10;
constexpr std::size_t kPackedHeader = 8;  // packed size, unpacked size

template <class T>
T read(const std::uint8_t* p) {
    T v{};
    std::memcpy(&v, p, sizeof(v));
    return v;
}

// Runs of at most this many bytes after unpacking: a full line of 16-bit sizes is far below.
constexpr std::size_t kMaxRunBytes = 16u << 20;

// Run-length lines as Surface::DrawRuns draws them (src/chaos/graph/blit.cpp): per line a series of code bytes, count =
// code & 0x7f. Count 0 ends the line. With bit 7 set one colour byte follows and is repeated count times, otherwise
// count colour bytes follow. Colour 0 is transparent and stays 0. A line may end before the width (the rest stays
// transparent), it may not run past it.
bool expand_runs(Blob runs, IndexedImage& out, std::string& error) {
    std::size_t at = 0;
    for (int y = 0; y < out.height; ++y) {
        std::uint8_t* line = out.pixels.data() + static_cast<std::size_t>(y) * out.width;
        int x = 0;
        for (;;) {
            if (at >= runs.size) {
                error = "run data ends inside line " + std::to_string(y);
                return false;
            }
            const std::uint8_t code = runs.data[at++];
            const int count = code & 0x7f;
            if (count == 0) break;
            if (count > out.width - x) {
                error = "run leaves line " + std::to_string(y);
                return false;
            }
            if ((code & 0x80) != 0) {
                if (at >= runs.size) {
                    error = "run data ends inside line " + std::to_string(y);
                    return false;
                }
                std::memset(line + x, runs.data[at++], static_cast<std::size_t>(count));
            } else {
                if (static_cast<std::size_t>(count) > runs.size - at) {
                    error = "run data ends inside line " + std::to_string(y);
                    return false;
                }
                std::memcpy(line + x, runs.data + at, static_cast<std::size_t>(count));
                at += static_cast<std::size_t>(count);
            }
            x += count;
        }
    }
    return true;
}

}  // namespace

bool unpack_lzo(Blob in, std::size_t limit, std::vector<std::uint8_t>& out, std::string& error) {
    if (kPackedHeader > in.size) {
        error = "packed header beyond the end";
        return false;
    }
    const auto packed_size = read<std::uint32_t>(in.data);
    const auto unpacked_size = read<std::uint32_t>(in.data + 4);
    if (unpacked_size > limit || packed_size > in.size - kPackedHeader) {
        error = "packed frame does not fit";
        return false;
    }
    out.assign(unpacked_size, 0);
    std::size_t written = 0;
    const LzoResult result = lzo1x_decompress({in.data + kPackedHeader, packed_size}, out, written);
    if (result != LzoResult::Ok || written != unpacked_size) {
        error = std::string("LZO: ") + to_string(result);
        return false;
    }
    return true;
}

int frame_count(Blob set) {
    if (set.size < kSetHeader) return -1;
    const auto count = read<std::int32_t>(set.data);
    return count;
}

bool read_frame_header(Blob set, int index, FrameHeader& out, std::string& error) {
    if (set.size < kSetHeader) {
        error = "bitmap set too short";
        return false;
    }
    const auto count = read<std::int32_t>(set.data);
    if (index < 0 || index >= count || kSetHeader + (static_cast<std::size_t>(index) + 1) * kFrameHeader > set.size) {
        error = "no frame " + std::to_string(index);
        return false;
    }
    const std::size_t header = kSetHeader + static_cast<std::size_t>(index) * kFrameHeader;
    const std::uint8_t* h = set.data + header;
    const auto offset = read<std::int32_t>(h);  // of the data, from the frame header
    out.origin_x = read<std::uint16_t>(h + 4);
    out.origin_y = read<std::uint16_t>(h + 6);
    out.width = read<std::uint16_t>(h + 8);
    out.height = read<std::uint16_t>(h + 10);
    out.packing = read<std::uint16_t>(h + 14);
    out.data = header + static_cast<std::size_t>(offset);
    if (offset < 0 || out.data > set.size) {
        error = "frame data beyond the end";
        return false;
    }
    return true;
}

bool decode_frame(Blob set, int index, IndexedImage& out, std::string& error) {
    FrameHeader frame;
    if (!read_frame_header(set, index, frame, error)) return false;
    const int width = frame.width;
    const int height = frame.height;
    const int packed = frame.packing;
    const std::size_t size = static_cast<std::size_t>(width) * height;
    const std::size_t data = frame.data;
    out.origin_x = frame.origin_x;
    out.origin_y = frame.origin_y;

    out.width = width;
    out.height = height;
    out.packing = packed;
    if (size > kMaxImageBytes) {
        error = "frame of " + std::to_string(width) + " x " + std::to_string(height) + " pixels is too large";
        return false;
    }
    if (packed == 0) {
        if (size > set.size - data) {
            error = "frame data beyond the end";
            return false;
        }
        out.pixels.assign(set.data + data, set.data + data + size);
        return true;
    }
    out.pixels.assign(size, 0);
    const Blob tail{set.data + data, set.size - data};
    if ((packed & 0xf) != 0xd) {
        // Any non-zero type is LZO (Unpack, src/chaos/io/unpack.cpp).
        std::vector<std::uint8_t> plain;
        if (!unpack_lzo(tail, size, plain, error)) return false;
        if (plain.size() != size) {
            error = "packed frame does not fit";
            return false;
        }
        out.pixels = std::move(plain);
        return true;
    }
    if ((packed >> 4) == 0) return expand_runs(tail, out, error);
    std::vector<std::uint8_t> runs;
    if (!unpack_lzo(tail, kMaxRunBytes, runs, error)) return false;
    return expand_runs({runs.data(), runs.size()}, out, error);
}

bool decode_palette(Blob plx, Palette& out, std::string& error) {
    if (plx.size != out.size() * 4) {
        error = "palette is not 256 entries";
        return false;
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        const std::uint8_t* e = plx.data + i * 4;
        out[i] =
            0xFF000000u | (static_cast<std::uint32_t>(e[0]) << 16) | (static_cast<std::uint32_t>(e[1]) << 8) | e[2];
    }
    return true;
}

}  // namespace funk
