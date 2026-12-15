#include "caption.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace funk {

namespace {

// The fonts of the game are Latin-1; the captions in the source are UTF-8 (two bytes for an umlaut).
std::string to_latin1(const std::string& utf8) {
    std::string out;
    for (std::size_t i = 0; i < utf8.size(); i++) {
        const auto c = static_cast<unsigned char>(utf8[i]);
        if ((c & 0xE0) == 0xC0 && i + 1 < utf8.size()) {
            out += static_cast<char>(((c & 0x1F) << 6) | (static_cast<unsigned char>(utf8[++i]) & 0x3F));
        } else {
            out += static_cast<char>(c);
        }
    }
    return out;
}

}  // namespace

void draw_caption(Image& image, const BitmapFont& font, const std::string& utf8, int right, int top, int scale) {
    const std::string text = to_latin1(utf8);
    int width = 0;
    for (const char c : text) {
        int w = 0;
        font.glyph(static_cast<unsigned char>(c), w);
        width += (w + 1) * scale;
    }
    for (const auto& [offset, colour] : {std::pair{scale, 0xFF000000u}, std::pair{0, 0xFFFFFFFFu}}) {
        int x = right - width + offset;
        for (const char c : text) {
            int w = 0;
            const std::vector<std::uint8_t> bits = font.glyph(static_cast<unsigned char>(c), w);
            for (int gy = 0; gy < font.height * scale; gy++) {
                for (int gx = 0; gx < w * scale; gx++) {
                    const int px = x + gx;
                    const int py = top + offset + gy;
                    if (!bits.empty() && bits[static_cast<std::size_t>(gy / scale * w + gx / scale)] && px >= 0 &&
                        px < image.width && py >= 0 && py < image.height) {
                        image.pixels[static_cast<std::size_t>(py) * image.width + px] = colour;
                    }
                }
            }
            x += (w + 1) * scale;
        }
    }
}

}  // namespace funk
