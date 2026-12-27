#include "data/font.h"

#include <cstring>

namespace funk {
namespace {

constexpr std::uint32_t kMagic = 0x3a584e46;  // "FNX:"
constexpr std::size_t kHeader = 0x28;

template <class T>
T read(Blob b, std::size_t at) {
    T v{};
    std::memcpy(&v, b.data + at, sizeof(v));
    return v;
}

std::size_t row_bytes(int width) {
    return static_cast<std::size_t>(width + 7) / 8;
}

}  // namespace

std::vector<std::uint8_t> BitmapFont::glyph(int character, int& width) const {
    width = 0;
    const int index = character - first;
    if (character < 0 || character > 255 || index < 0 || index >= count) return {};
    width = widths[static_cast<std::size_t>(character)];
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * height, 0);
    const std::size_t start = offsets[static_cast<std::size_t>(index)];
    const std::size_t bytes = row_bytes(width) * static_cast<std::size_t>(height);
    if (start > bits.size() || bytes > bits.size() - start) return {};
    for (int y = 0; y < height; ++y) {
        const std::uint8_t* row = bits.data() + start + static_cast<std::size_t>(y) * row_bytes(width);
        for (int x = 0; x < width; ++x)
            pixels[static_cast<std::size_t>(y) * width + x] = (row[x / 8] >> (7 - x % 8)) & 1;
    }
    return pixels;
}

bool read_font(Blob fnx, BitmapFont& out, std::string& error) {
    if (fnx.size < kHeader) {
        error = "font too short";
        return false;
    }
    out = {};
    out.magic = read<std::uint32_t>(fnx, 0);
    if (out.magic != kMagic) {
        error = "not a font";
        return false;
    }
    out.version = read<std::uint32_t>(fnx, 4);
    out.unknown8 = read<std::uint32_t>(fnx, 8);
    const auto height = read<std::int32_t>(fnx, 0x0c);
    out.unknown10 = read<std::uint32_t>(fnx, 0x10);
    out.first = read<std::int32_t>(fnx, 0x14);
    out.count = read<std::int32_t>(fnx, 0x18);
    const std::size_t offsets = read<std::uint32_t>(fnx, 0x1c);
    const std::size_t widths = read<std::uint32_t>(fnx, 0x20);
    const std::size_t bits = read<std::uint32_t>(fnx, 0x24);
    if (height < 0 || height > 255 || out.first < 0 || out.first > 255 || out.count < 0 ||
        out.count > 256 - out.first) {
        error = "font size out of range";
        return false;
    }
    out.height = height;
    const auto count = static_cast<std::size_t>(out.count);
    if (offsets > fnx.size || count > (fnx.size - offsets) / 4 || widths > fnx.size || fnx.size - widths < 256 ||
        bits > fnx.size) {
        error = "font tables beyond the end";
        return false;
    }
    out.offsets.resize(count);
    if (count > 0) std::memcpy(out.offsets.data(), fnx.data + offsets, count * 4);
    out.widths.assign(fnx.data + widths, fnx.data + widths + 256);
    out.bits.assign(fnx.data + bits, fnx.data + fnx.size);
    // every character that has a width must have its pixels
    for (int c = out.first; c < out.first + out.count; ++c) {
        int width = 0;
        const bool empty = out.glyph(c, width).empty();
        if (width != 0 && out.height != 0 && empty) {
            error = "glyph of character " + std::to_string(c) + " beyond the end";
            return false;
        }
    }
    return true;
}

}  // namespace funk
