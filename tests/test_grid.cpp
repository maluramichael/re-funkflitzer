// Track grids (track.grd).
#include <algorithm>
#include <cstring>
#include <set>

#include "data/grid.h"
#include "data/resblock.h"
#include "re/test.h"

using re::test::check;

namespace {

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

void putf(std::vector<std::uint8_t>& b, float v) {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, 4);
    put32(b, u);
}

// 2 x 2 cells with rows 4 apart: types 1 2 / 3 4, heights 256 512 / 768 1024 (1.0, 2.0, 3.0, 4.0 above the base 10).
std::vector<std::uint8_t> small_grid() {
    std::vector<std::uint8_t> b;
    put32(b, 0xbacabaca);
    put32(b, 0x64);
    putf(b, -5);
    putf(b, -6);
    putf(b, 10);
    putf(b, 2);
    put32(b, 2);  // shift: rows of 4
    put32(b, 2);  // width
    put32(b, 2);  // height
    put32(b, 8);  // heights behind the 8 type cells
    b.insert(b.end(), {1, 2, 0, 0, 3, 4, 0, 0});
    for (int v : {256, 512, 0, 0, 768, 1024, 0, 0}) {
        b.push_back(static_cast<std::uint8_t>(v));
        b.push_back(static_cast<std::uint8_t>(v >> 8));
    }
    return b;
}

}  // namespace

RE_TEST(grid_small) {
    const auto bytes = small_grid();
    funk::TrackGrid grid;
    std::string error;
    check(funk::read_grid({bytes.data(), bytes.size()}, grid, error), "read: " + error);
    check(grid.origin_x == -5 && grid.origin_y == -6 && grid.scale == 2 && grid.shift == 2, "header");
    check(grid.types.size() == 8 && grid.types[grid.index(1, 1)] == 4, "type of cell 1, 1");
    check(grid.height_at(grid.index(0, 1)) == 13.0f && grid.height_at(grid.index(1, 1)) == 14.0f, "heights");
}

RE_TEST(grid_rejects_bad_files) {
    const auto bytes = small_grid();
    funk::TrackGrid grid;
    std::string error;
    check(!funk::read_grid({bytes.data(), bytes.size() - 1}, grid, error), "heights cut short");
    check(!funk::read_grid({bytes.data(), 0x20}, grid, error), "header cut short");
    auto wide = bytes;
    wide[0x1c] = 5;  // wider than a row
    check(!funk::read_grid({wide.data(), wide.size()}, grid, error), "width beyond the row");
    auto magic = bytes;
    magic[1] = 0;
    check(!funk::read_grid({magic.data(), magic.size()}, grid, error), "wrong magic");
}

RE_TEST_DATA(frogpond_grid) {
    funk::ResBlock block;
    check(block.load(game_dir + "/Data/frogpond.rbx"), "frogpond.rbx: " + block.error());
    funk::TrackGrid grid;
    std::string error;
    check(funk::read_grid(block.find("track.grd"), grid, error), "track.grd: " + error);
    check(grid.shift == 9 && grid.width == 512 && grid.height == 429, "512 x 429 cells, rows of 512");
    check(grid.types.size() == 429u * 512u && grid.heights.size() == grid.types.size(), "data for every cell");
    const std::set<std::uint8_t> types(grid.types.begin(), grid.types.end());
    check(types.size() > 1, "more than one surface type, got " + std::to_string(types.size()));
    const auto [lowest, highest] = std::minmax_element(grid.heights.begin(), grid.heights.end());
    check(grid.height_at(static_cast<std::size_t>(lowest - grid.heights.begin())) <
              grid.height_at(static_cast<std::size_t>(highest - grid.heights.begin())),
          "heights vary");
}
