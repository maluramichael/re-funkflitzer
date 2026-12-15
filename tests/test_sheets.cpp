// Contact sheets of the image formats for looking at them. Written only when FUNKFLITZER_SHEETS names a folder:
// FUNKFLITZER_SHEETS=<folder> funkflitzer_test.exe <game dir> contact_sheets
#include <algorithm>
#include <cstdlib>
#include <string>

#include "data/bitmap.h"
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
