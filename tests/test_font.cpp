// Fonts (.fnx).
#include <cstring>

#include "data/font.h"
#include "data/resblock.h"
#include "re/test.h"

using re::test::check;

namespace {

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

// Characters 65 and 66 (count 2), height 2: "A" is 3 wide (rows 101, 010), "B" 9 wide (two bytes per row).
std::vector<std::uint8_t> tiny_font() {
    std::vector<std::uint8_t> b;
    put32(b, 0x3a584e46);
    put32(b, 0x10000);
    put32(b, 1);
    put32(b, 2);  // height
    put32(b, 0);
    put32(b, 65);  // first
    put32(b, 2);   // count
    put32(b, 0x28);
    put32(b, 0x30);
    put32(b, 0x30 + 256);
    put32(b, 0);  // glyph A at 0
    put32(b, 2);  // glyph B at 2
    std::vector<std::uint8_t> widths(256, 0);
    widths[65] = 3;
    widths[66] = 9;
    b.insert(b.end(), widths.begin(), widths.end());
    b.insert(b.end(), {0xa0, 0x40, 0xff, 0x80, 0x00, 0x00});
    return b;
}

}  // namespace

RE_TEST(font_tiny) {
    const auto bytes = tiny_font();
    funk::BitmapFont font;
    std::string error;
    check(funk::read_font({bytes.data(), bytes.size()}, font, error), "read: " + error);
    check(font.height == 2 && font.first == 65 && font.count == 2, "header");
    int width = 0;
    check(font.glyph(65, width) == std::vector<std::uint8_t>({1, 0, 1, 0, 1, 0}) && width == 3, "A is 101 / 010");
    const auto b = font.glyph(66, width);
    check(width == 9 && b.size() == 18 && b[8] == 1 && b[9] == 0 && b[17] == 0, "B uses two bytes per row");
    check(font.glyph(67, width).empty() && width == 0, "C is not in the font");
}

RE_TEST(font_rejects_bad_files) {
    const auto bytes = tiny_font();
    funk::BitmapFont font;
    std::string error;
    check(!funk::read_font({bytes.data(), bytes.size() - 1}, font, error), "last glyph cut off");
    check(!funk::read_font({bytes.data(), 0x10}, font, error), "header cut short");
    auto magic = bytes;
    magic[0] = 'X';
    check(!funk::read_font({magic.data(), magic.size()}, font, error), "wrong magic");
}

RE_TEST_DATA(game_fonts) {
    funk::ResBlock block;
    check(block.load(game_dir + "/Data/main.rbx"), "main.rbx: " + block.error());
    for (const char* name : {"font1.fnx", "font2.fnx", "font3.fnx", "font4.fnx"}) {
        funk::BitmapFont font;
        std::string error;
        check(funk::read_font(block.find(name), font, error), std::string(name) + ": " + error);
        check(font.first == 32 && font.count == 224, std::string(name) + " has characters 32 to 255");
        int width = 0;
        const auto a = font.glyph('A', width);
        bool set = false;
        for (std::uint8_t p : a) set = set || p != 0;
        check(width > 0 && a.size() == static_cast<std::size_t>(width) * font.height && set,
              std::string(name) + ": A has pixels");
    }
}
