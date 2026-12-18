#include "gfx/hud.h"

namespace funk {

namespace {

// g_fixedColors of src/chaos/graph/palette.cpp
const std::uint8_t kFixed[17][3] = {
    {0x00, 0x00, 0x00}, {0x00, 0x00, 0xa8}, {0x00, 0xa8, 0x00}, {0x00, 0xa8, 0xa8}, {0xa8, 0x00, 0x00},
    {0xa8, 0x00, 0xa8}, {0xa8, 0x55, 0xa8}, {0xa8, 0xa8, 0xa8}, {0x55, 0x55, 0x55}, {0x55, 0x55, 0xff},
    {0x00, 0xff, 0x00}, {0x55, 0xff, 0xff}, {0xff, 0x55, 0x55}, {0xff, 0x55, 0xff}, {0xff, 0x00, 0x00},
    {0xff, 0xff, 0x00}, {0xff, 0xff, 0xff},
};

bool load_one(const ResBlock& block, const char* name, BitmapFont& font, std::string& error) {
    std::string reason;
    if (!read_font(block.find(name), font, reason)) {
        error = std::string(name) + ": " + reason;
        return false;
    }
    return true;
}

// Font::DrawChar: returns how far the pen moves.
int draw_char(Image& image, const BitmapFont& font, int x, int y, unsigned char c, std::uint32_t color) {
    int width = 0;
    const std::vector<std::uint8_t> pixels = font.glyph(c, width);
    if (width == 0) return 0;
    if (c == ' ' || pixels.empty()) return width;
    const int height = font.height;
    const int shadow_width = height >> 3;
    const int draw_width = width + shadow_width;
    if (x < 0 || y < 0 || x + draw_width > image.width || y + height > image.height) return width;

    const std::uint32_t paint = color | 0xFF000000u;
    for (int row = 0; row < height; ++row) {
        std::uint32_t* dest = &image.pixels[static_cast<std::size_t>(y + row) * image.width + x];
        int pending = 0;  // shadow pixels still to set behind the last set pixel
        for (int col = 0; col < width; ++col, ++dest) {
            if (pixels[static_cast<std::size_t>(row) * width + col] != 0) {
                *dest = paint;
                pending = shadow_width;
            } else if (pending > 0) {
                *dest = 0xFF000000u;
                --pending;
            }
        }
        for (; pending > 0; --pending) *dest++ = 0xFF000000u;
    }
    return width;
}

}  // namespace

bool HudFonts::load(const std::string& data_dir, std::string& error) {
    ResBlock block;
    if (!block.load(data_dir + "/main.rbx")) {
        error = block.error();
        return false;
    }
    return load_one(block, "font1.fnx", large, error) && load_one(block, "font2.fnx", status, error) &&
           load_one(block, "font3.fnx", small, error) && load_one(block, "font4.fnx", name, error);
}

int text_width(const BitmapFont& font, const std::string& text) {
    int width = 0;
    for (const char c : text) width += font.widths.empty() ? 0 : font.widths[static_cast<unsigned char>(c)];
    return width + (font.height >> 3);
}

void draw_text(Image& image, const BitmapFont& font, int x, int y, const std::string& text, std::uint32_t color) {
    for (const char c : text) x += draw_char(image, font, x, y, static_cast<unsigned char>(c), color);
}

void print(Image& image, const BitmapFont& font, const std::string& text, int x, int y, std::uint32_t color) {
    const int width = text_width(font, text);
    const int px = x == 0 ? (image.width - width) >> 1 : (x < 0 ? image.width - width + x : x);
    const int py = y == 0 ? (image.height - font.height) >> 1 : (y < 0 ? image.height - font.height + y : y);
    draw_text(image, font, px, py, text, color);
}

std::uint32_t fixed_color(int index) {
    const std::uint8_t* c = kFixed[index < 0 ? 0 : (index > 16 ? 16 : index)];
    return 0xFF000000u | static_cast<std::uint32_t>(c[0]) << 16 | static_cast<std::uint32_t>(c[1]) << 8 | c[2];
}

}  // namespace funk
