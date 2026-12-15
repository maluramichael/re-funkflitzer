#include "gfx/image.h"

#include <cstdio>

namespace funk {
namespace {

void put16(std::vector<std::uint8_t>& b, unsigned v) {
    b.push_back(static_cast<std::uint8_t>(v));
    b.push_back(static_cast<std::uint8_t>(v >> 8));
}

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    put16(b, v & 0xffff);
    put16(b, v >> 16);
}

}  // namespace

bool save_bmp(const Image& image, const std::string& path) {
    const std::uint32_t row = (static_cast<std::uint32_t>(image.width) * 3 + 3) & ~3u;
    const std::uint32_t data = row * static_cast<std::uint32_t>(image.height);
    std::vector<std::uint8_t> b;
    b.reserve(54 + data);
    b.push_back('B');
    b.push_back('M');
    put32(b, 54 + data);
    put32(b, 0);
    put32(b, 54);
    put32(b, 40);
    put32(b, static_cast<std::uint32_t>(image.width));
    put32(b, static_cast<std::uint32_t>(image.height));  // positive: rows bottom to top
    put16(b, 1);
    put16(b, 24);
    put32(b, 0);
    put32(b, data);
    put32(b, 2835);
    put32(b, 2835);
    put32(b, 0);
    put32(b, 0);
    for (int y = image.height - 1; y >= 0; --y) {
        std::size_t start = b.size();
        for (int x = 0; x < image.width; ++x) {
            const std::uint32_t p = image.at(x, y);
            b.push_back(static_cast<std::uint8_t>(p));
            b.push_back(static_cast<std::uint8_t>(p >> 8));
            b.push_back(static_cast<std::uint8_t>(p >> 16));
        }
        while (b.size() - start < row) b.push_back(0);
    }
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool ok = std::fwrite(b.data(), 1, b.size(), f) == b.size();
    return std::fclose(f) == 0 && ok;
}

}  // namespace funk
