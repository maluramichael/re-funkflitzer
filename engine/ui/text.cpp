#include "ui/text.h"

#include <algorithm>

namespace funk::ui {

// 0x00433f50
void draw_string(Canvas& canvas, const TbFont& font, const std::string& text, int x, int y, int length) {
    ClipBox clip = canvas.clip();
    if (!canvas.clip_is_set()) clip = {0, 0, canvas.width, canvas.height};
    if (!(y < clip.y + clip.height && font.glyphs[0].line_height + y >= clip.y && x < clip.x + clip.width)) return;
    std::size_t at = 0;
    const std::size_t end =
        length < 0 ? text.size() : std::min<std::size_t>(text.size(), static_cast<std::size_t>(length));
    // glyphs that end left of the clip only move the pen
    for (; at < end; ++at) {
        const TbGlyph& g = font.glyphs[static_cast<unsigned char>(text[at])];
        if (g.width + x + g.left >= clip.x) break;
        x += g.advance;
    }
    for (; at < end; ++at) {
        const TbGlyph& g = font.glyphs[static_cast<unsigned char>(text[at])];
        int skip_x = 0, skip_y = 0;
        int gx = g.left + x, gy = g.top + y;
        int rows = g.height, columns = g.width;
        if (gx >= clip.x + clip.width) break;
        if (gx + columns > clip.x + clip.width) columns = clip.width - gx + clip.x;
        if (gx < clip.x) {
            skip_x = clip.x - gx;
            columns += gx - clip.x;
            gx = clip.x;
        }
        if (gy + rows > clip.y + clip.height) rows = clip.height - gy + clip.y;
        if (gy < clip.y) {
            skip_y = clip.y - gy;
            rows += gy - clip.y;
            gy = clip.y;
        }
        const std::size_t words = static_cast<std::size_t>((g.width + 31) / 32);
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < columns; ++col) {
                const int c = skip_x + col;
                const std::uint32_t w = font.word(g.offset + static_cast<std::size_t>(skip_y + row) * words +
                                                  static_cast<std::size_t>(c / 32));
                if ((w >> (31 - c % 32)) & 1)
                    canvas.pixels[static_cast<std::size_t>(gy + row) * canvas.width + gx + col] =
                        static_cast<std::uint8_t>(canvas.color);
            }
        }
        x += g.advance;
    }
}

// 0x0042fe70
void draw_shadowed_text(Canvas& canvas, const TbFont& font, const std::string& text, int x, int y, int color,
                        int shadow) {
    canvas.color = shadow;
    draw_string(canvas, font, text, x - 3, y + 3);
    canvas.color = color;
    draw_string(canvas, font, text, x, y);
}

// 0x00439c20
int find_nearest(const Palette& palette, std::uint32_t rgb, int first, int count) {
    int nearest = 0;
    unsigned best = 0xffffffffu;
    for (int i = first; i < first + count; ++i) {
        const std::uint32_t c = palette[static_cast<std::size_t>(i)];
        const int red = (static_cast<int>(rgb >> 16 & 0xff) - static_cast<int>(c >> 16 & 0xff)) * 0x76 / 100;
        const int green = (static_cast<int>(rgb >> 8 & 0xff) - static_cast<int>(c >> 8 & 0xff)) * 0x4b / 100;
        const int blue = (static_cast<int>(rgb & 0xff) - static_cast<int>(c & 0xff)) * 0x4b / 100;
        const unsigned distance = static_cast<unsigned>(blue * blue + green * green + red * red);
        if (distance < best) {
            best = distance;
            nearest = i;
        }
    }
    return nearest;
}

// 0x0042fee0
void draw_rgb_text(Canvas& canvas, const Palette& palette, const TbFont& font, const std::string& text, int x, int y,
                   std::uint32_t colorref) {
    const std::uint32_t rgb = (colorref & 0xff) << 16 | (colorref & 0xff00) | (colorref >> 16 & 0xff);
    draw_shadowed_text(canvas, font, text, x, y, find_nearest(palette, rgb, 10, 0xec),
                       find_nearest(palette, 0, 10, 0xec));
}

// 0x0042ff70
void draw_styled_text(Canvas& canvas, const Palette& palette, const TbFont& font, const std::string& text, int x, int y,
                      int style) {
    std::uint32_t color = 0xf8f8f8;
    switch (style) {
        case 1:
            color = 0xfef00e;
            break;
        case 2:
            color = 0xffff;
            break;
        case 3:
            color = 0xff00;
            break;
        case 4:
            color = 0x5555ff;
            break;
        default:
            break;
    }
    draw_rgb_text(canvas, palette, font, text, x, y, color);
}

}  // namespace funk::ui
