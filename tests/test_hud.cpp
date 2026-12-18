// The text over the race picture: the game's fonts, drawn like Font::DrawChar and Messages::Print.
#include "gfx/hud.h"
#include "re/test.h"

using re::test::check;

RE_TEST_DATA(hud_draws_with_the_game_fonts) {
    funk::HudFonts fonts;
    std::string error;
    check(fonts.load(game_dir + "/Data", error), "load: " + error);

    // the width is the sum of the character widths plus height / 8 for the shadow
    int a = 0, b = 0;
    fonts.status.glyph('A', a);
    fonts.status.glyph('B', b);
    check(funk::text_width(fonts.status, "AB") == a + b + (fonts.status.height >> 3), "width of AB");
    check(funk::text_width(fonts.status, "") == fonts.status.height >> 3, "width of nothing is the shadow");

    // a text sets pixels of its colour and black shadow pixels, and nothing outside its box
    funk::Image image(200, 60, 0xFF123456u);
    funk::draw_text(image, fonts.status, 10, 10, "Zeit", 0xFFFFFFFFu);
    int white = 0, black = 0, outside = 0;
    const int width = funk::text_width(fonts.status, "Zeit");
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            const std::uint32_t p = image.at(x, y);
            const bool inside = x >= 10 && x < 10 + width && y >= 10 && y < 10 + fonts.status.height;
            if (p == 0xFFFFFFFFu)
                ++white;
            else if (p == 0xFF000000u)
                ++black;
            else if (p != 0xFF123456u)
                ++outside;
            if (!inside && p != 0xFF123456u) ++outside;
        }
    }
    check(white > 20 && black > 5 && outside == 0, "white " + std::to_string(white) + ", black " +
                                                       std::to_string(black) + ", outside " + std::to_string(outside));

    // Messages::Print: 0 centres, a negative value counts from the right edge
    funk::Image centred(200, 60, 0xFF123456u), right(200, 60, 0xFF123456u);
    funk::print(centred, fonts.status, "Zeit", 0, 5, 0xFFFFFFFFu);
    funk::print(right, fonts.status, "Zeit", -5, 5, 0xFFFFFFFFu);
    auto first_white = [](const funk::Image& i) {
        for (int x = 0; x < i.width; ++x)
            for (int y = 0; y < i.height; ++y)
                if (i.at(x, y) == 0xFFFFFFFFu) return x;
        return -1;
    };
    check(first_white(centred) >= (200 - width) / 2 && first_white(centred) < (200 - width) / 2 + 6, "centred");
    check(first_white(right) >= 200 - width - 5 && first_white(right) < 200 - width - 5 + 6, "from the right edge");
}
