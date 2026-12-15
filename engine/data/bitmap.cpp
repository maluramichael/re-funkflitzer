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

}  // namespace

bool decode_frame(Blob set, int index, IndexedImage& out, std::string& error) {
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
    const auto width = read<std::uint16_t>(h + 8);
    const auto height = read<std::uint16_t>(h + 10);
    const auto packed = read<std::uint16_t>(h + 14);
    const std::size_t size = static_cast<std::size_t>(width) * height;
    const std::size_t data = header + static_cast<std::size_t>(offset);
    if (offset < 0 || data > set.size) {
        error = "frame data beyond the end";
        return false;
    }

    out.width = width;
    out.height = height;
    out.pixels.assign(size, 0);
    if (packed == 0) {
        if (size > set.size - data) {
            error = "frame data beyond the end";
            return false;
        }
        std::memcpy(out.pixels.data(), set.data + data, size);
        return true;
    }
    if ((packed & 0xf) == 0xd) {
        error = "run-length frames are not supported yet";
        return false;
    }
    if (kPackedHeader > set.size - data) {
        error = "packed header beyond the end";
        return false;
    }
    const auto packed_size = read<std::uint32_t>(set.data + data);
    const auto unpacked_size = read<std::uint32_t>(set.data + data + 4);
    if (unpacked_size != size || packed_size > set.size - data - kPackedHeader) {
        error = "packed frame does not fit";
        return false;
    }
    std::size_t written = 0;
    const LzoResult result = lzo1x_decompress({set.data + data + kPackedHeader, packed_size}, out.pixels, written);
    if (result != LzoResult::Ok || written != size) {
        error = std::string("LZO: ") + to_string(result);
        return false;
    }
    return true;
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
