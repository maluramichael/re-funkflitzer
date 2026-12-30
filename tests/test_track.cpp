// FROGPOND from the game data: backdrop, palette and the 1920 x 1080 view.
#include <set>

#include "data/resblock.h"
#include "gfx/view.h"
#include "re/test.h"
#include "world/track.h"

using re::test::check;

RE_TEST_DATA(frogpond_backdrop) {
    funk::Track track;
    std::string error;
    check(funk::load_track(game_dir + "/Data", "frogpond", track, error), "load: " + error);
    check(track.backdrop.width == 2400 && track.backdrop.height == 1800, "backdrop 2400x1800");
    check(track.backdrop.pixels.size() == 2400u * 1800u, "4,320,000 pixels unpacked");
    const std::set<std::uint8_t> used(track.backdrop.pixels.begin(), track.backdrop.pixels.end());
    check(used.size() > 100, "backdrop uses more than 100 colours, got " + std::to_string(used.size()));

    // track.plx is the palette Track::LoadPalette takes from main.rbx as load1.plx (FROGPOND is track 1)
    funk::ResBlock main;
    check(main.load(game_dir + "/Data/main.rbx"), "main.rbx: " + main.error());
    funk::Palette load1{};
    check(funk::decode_palette(main.find("load1.plx"), load1, error), "load1.plx: " + error);
    check(load1 == track.palette, "track.plx equals load1.plx");

    const funk::Image view = funk::render_view(track.backdrop, track.palette, 1920, 1080, 1200, 900);
    check(view.width == 1920 && view.height == 1080, "view 1920x1080");
    const std::set<std::uint32_t> colours(view.pixels.begin(), view.pixels.end());
    check(colours.size() > 100, "view is not uniform");
}

RE_TEST(gamma_of_the_palette) {
    funk::Palette original{};
    original.fill(0xff406080u);
    original[100] = 0xff406400u;
    funk::Palette palette = original;
    funk::apply_gamma(palette, 50);
    check(palette == original, "50 changes nothing");
    funk::apply_gamma(palette, 100);
    // gamma 2, so 255 * sqrt(v / 255): 64 -> 128, 100 -> 160, 0 stays
    check(palette[100] == 0xff80a000u, "entry 100 brightened");
    for (std::size_t i = 0; i < palette.size(); ++i) {
        const bool fixed = i < 10 || i > 245;
        check((palette[i] == original[i]) == fixed, "entries 10 to 245 change, got entry " + std::to_string(i));
    }
}
