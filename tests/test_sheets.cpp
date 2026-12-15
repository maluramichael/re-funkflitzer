// Contact sheets of the image formats for looking at them. Written only when FUNKFLITZER_SHEETS names a folder:
// FUNKFLITZER_SHEETS=<folder> funkflitzer_test.exe <game dir> contact_sheets
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "data/bitmap.h"
#include "data/depth.h"
#include "data/font.h"
#include "data/resblock.h"
#include "gfx/image.h"
#include "re/test.h"

using re::test::check;

namespace {

constexpr int kCell = 96;
constexpr int kColumns = 10;

// Tiles on a grid, each shrunk by whole numbers to fit its cell.
class Sheet {
public:
    explicit Sheet(int rows) : image_(kColumns * kCell, rows * kCell, 0xFF303030u) {}

    void add(const funk::IndexedImage& tile, const funk::Palette& palette) {
        const int n = used_++;
        if (tile.width == 0 || tile.height == 0) return;
        const int step = std::max(1, std::max((tile.width + kCell - 1) / kCell, (tile.height + kCell - 1) / kCell));
        const int ox = (n % kColumns) * kCell;
        const int oy = (n / kColumns) * kCell;
        for (int y = 0; y < tile.height / step && y < kCell; ++y) {
            for (int x = 0; x < tile.width / step && x < kCell; ++x) {
                const std::uint8_t index = tile.pixels[static_cast<std::size_t>(y * step) * tile.width + x * step];
                std::uint32_t colour = palette[index];
                if (index == 0) colour = ((x / 4 + y / 4) & 1) != 0 ? 0xFFFF00FFu : 0xFF800080u;  // transparent
                image_.pixels[static_cast<std::size_t>(oy + y) * image_.width + ox + x] = colour;
            }
        }
    }

    // Next tile starts on a new row.
    void skip_to_row() { used_ = (used_ + kColumns - 1) / kColumns * kColumns; }

    bool save(const std::string& path) const { return funk::save_bmp(image_, path); }

private:
    funk::Image image_;
    int used_ = 0;
};

// Greys with colour 0 left to the sheet.
funk::Palette grey_palette() {
    funk::Palette p{};
    for (std::size_t i = 0; i < p.size(); ++i) {
        const auto v = static_cast<std::uint32_t>(i);
        p[i] = 0xFF000000u | (v << 16) | (v << 8) | v;
    }
    return p;
}

}  // namespace

RE_TEST_DATA(contact_sheets) {
    const char* folder = std::getenv("FUNKFLITZER_SHEETS");
    if (folder == nullptr) return;
    const std::string out = folder;
    std::string error;

    // run-length frames, every Nth one of an archive: the loading screen texts of main.rbx and the sprites of a track
    Sheet runs(8);
    const struct {
        const char* archive;
        const char* palette;
        int every;
    } sources[] = {{"main.rbx", "load1.plx", 5}, {"frogpond.rbx", "track.plx", 40}};
    for (const auto& source : sources) {
        funk::ResBlock block;
        check(block.load(game_dir + "/Data/" + source.archive), std::string(source.archive) + ": " + block.error());
        funk::Palette palette = grey_palette();
        check(funk::decode_palette(block.find(source.palette), palette, error), std::string(source.palette) + error);
        int seen = 0;
        int shown = 0;
        for (std::size_t i = 0; i < block.count() && shown < 40; ++i) {
            const std::string& name = block.name(i);
            if (name.size() < 4 || name.substr(name.size() - 4) != ".BMX") continue;
            const funk::Blob set = block.data(i);
            for (int f = 0; f < funk::frame_count(set) && shown < 40; ++f) {
                funk::IndexedImage image;
                if (!funk::decode_frame(set, f, image, error) || (image.packing & 0xf) != 0xd) continue;
                if (seen++ % source.every == 0) {
                    runs.add(image, palette);
                    ++shown;
                }
            }
        }
        check(shown > 0, std::string(source.archive) + " has run-length frames");
        runs.skip_to_row();
    }
    check(runs.save(out + "/welle2_bmx_runs.bmp"), "write welle2_bmx_runs.bmp");
}

// Depth as grey, near (small values) dark, between the lowest and the highest value in the data.
std::uint32_t depth_colour(std::uint16_t depth, std::uint16_t lowest, std::uint16_t highest) {
    const std::uint32_t v = highest == lowest ? 0 : (depth - lowest) * 255u / (highest - lowest);
    return 0xFF000000u | (v << 16) | (v << 8) | v;
}

RE_TEST_DATA(contact_sheets_depth) {
    const char* folder = std::getenv("FUNKFLITZER_SHEETS");
    if (folder == nullptr) return;
    const std::string out = folder;
    std::string error;
    funk::ResBlock block;
    check(block.load(game_dir + "/Data/frogpond.rbx"), "frogpond.rbx: " + block.error());

    // the depth of the whole backdrop, every 4th pixel
    funk::DepthFrame track;
    check(funk::decode_depth_frame(block.find("track.zbx"), 0, track, error), "track.zbx: " + error);
    const auto [lowest, highest] = std::minmax_element(track.depths.begin(), track.depths.end());
    funk::Image whole(track.width / 4, track.height / 4);
    for (int y = 0; y < whole.height; ++y) {
        for (int x = 0; x < whole.width; ++x) {
            whole.pixels[static_cast<std::size_t>(y) * whole.width + x] =
                depth_colour(track.depths[static_cast<std::size_t>(y * 4) * track.width + x * 4], *lowest, *highest);
        }
    }
    check(funk::save_bmp(whole, out + "/welle2_zbx.bmp"), "write welle2_zbx.bmp");

    // the masks of some sprites, drawn where the sprite has visible pixels
    funk::ResBlock yard;
    check(yard.load(game_dir + "/Data/BackYard.rbx"), "BackYard.rbx: " + yard.error());
    funk::Image sprites(kColumns * kCell, 3 * kCell, 0xFF303030u);
    int tile = 0;
    for (const char* mask : {"FILE0401.ZBX", "FILE0415.ZBX", "FILE0427.ZBX"}) {
        char sprite[16];
        std::snprintf(sprite, sizeof(sprite), "FILE%04d.BMX", std::stoi(std::string(mask).substr(4, 4)) - 1);
        const funk::Blob bmx = yard.find(sprite);
        const funk::Blob zbx = yard.find(mask);
        for (int f = 0; f < funk::frame_count(zbx) && tile < kColumns * 3; f += 2, ++tile) {
            funk::IndexedImage image;
            funk::DepthFrame depth;
            check(funk::decode_frame(bmx, f, image, error), std::string(sprite) + ": " + error);
            check(funk::decode_depth_frame(zbx, f, depth, error), std::string(mask) + ": " + error);
            if (depth.depths.empty()) continue;
            const auto [near_depth, far_depth] = std::minmax_element(depth.depths.begin(), depth.depths.end());
            const int step =
                std::max(1, std::max((image.width + kCell - 1) / kCell, (image.height + kCell - 1) / kCell));
            std::size_t next = 0;
            for (int y = 0; y < image.height; ++y) {
                for (int x = 0; x < image.width; ++x) {
                    if (image.pixels[static_cast<std::size_t>(y) * image.width + x] == 0) continue;
                    const std::uint16_t d = depth.depths[next++];
                    if (x % step != 0 || y % step != 0 || x / step >= kCell || y / step >= kCell) continue;
                    sprites.pixels[static_cast<std::size_t>((tile / kColumns) * kCell + y / step) * sprites.width +
                                   (tile % kColumns) * kCell + x / step] = depth_colour(d, *near_depth, *far_depth);
                }
            }
        }
    }
    check(funk::save_bmp(sprites, out + "/welle2_zbx_sprites.bmp"), "write welle2_zbx_sprites.bmp");
}

// The four fonts of main.rbx, one line of text each, white on blue.
RE_TEST_DATA(contact_sheets_fonts) {
    const char* folder = std::getenv("FUNKFLITZER_SHEETS");
    if (folder == nullptr) return;
    funk::ResBlock block;
    check(block.load(game_dir + "/Data/main.rbx"), "main.rbx: " + block.error());
    funk::Image sheet(1000, 4 * 70, 0xFF203060u);
    int top = 0;
    for (const char* name : {"font1.fnx", "font2.fnx", "font3.fnx", "font4.fnx"}) {
        funk::BitmapFont font;
        std::string error;
        check(funk::read_font(block.find(name), font, error), std::string(name) + ": " + error);
        int x = 10;
        for (const char* c = "FUNKFLITZER Rennen 0123456789 \xe4\xf6\xfc\xdf"; *c != 0; ++c) {
            int width = 0;
            const auto pixels = font.glyph(static_cast<unsigned char>(*c), width);
            for (int py = 0; py < font.height && !pixels.empty(); ++py) {
                for (int px = 0; px < width && x + px < sheet.width; ++px) {
                    if (pixels[static_cast<std::size_t>(py) * width + px] != 0)
                        sheet.pixels[static_cast<std::size_t>(top + 10 + py) * sheet.width + x + px] = 0xFFFFFFFFu;
                }
            }
            x += width;
        }
        top += 70;
    }
    check(funk::save_bmp(sheet, std::string(folder) + "/welle2_fnx.bmp"), "write welle2_fnx.bmp");
}
