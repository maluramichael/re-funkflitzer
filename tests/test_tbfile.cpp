// Interface files of the volume: chunk files, bitmap tables and RIFF palettes.
#include <cstring>

#include "data/tbfile.h"
#include "data/volume.h"
#include "re/test.h"

using re::test::check;

namespace {

using Bytes = std::vector<std::uint8_t>;

void put32(Bytes& b, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

void chunk(Bytes& b, const char* tag, const Bytes& data, bool container = false) {
    b.insert(b.end(), tag, tag + 4);
    put32(b, static_cast<std::uint32_t>(data.size()) | (container ? 0x80000000u : 0));
    b.insert(b.end(), data.begin(), data.end());
}

funk::Blob blob(const Bytes& b) {
    return {b.data(), b.size()};
}

// A table of one 3x2 image, stored as 4 byte rows.
Bytes small_table() {
    Bytes inf = {0xe9, 0x03, 1, 0, 8, 0, 0, 0, 0, 0, 3, 0, 2, 0};
    Bytes pal(1024, 0);
    pal[4] = 9;  // entry 1: red
    Bytes bmp = {3, 0, 2, 0, 0};
    const Bytes body = {1, 2, 3, 0, 5, 6, 7, 0};
    put32(bmp, static_cast<std::uint32_t>(body.size()) + 4);
    put32(bmp, 8);
    bmp.insert(bmp.end(), body.begin(), body.end());
    Bytes file;
    chunk(file, "INF:", inf);
    chunk(file, "PAL:", pal);
    chunk(file, "BMP:", bmp);
    return file;
}

}  // namespace

RE_TEST(chunks_nest_and_end_with_the_file) {
    Bytes file;
    chunk(file, "ABC:", {1, 2, 3});
    Bytes inner;
    chunk(inner, "IN1:", {4});
    chunk(inner, "IN2:", {});
    chunk(file, "ITF:", inner, true);
    std::vector<funk::Chunk> chunks;
    std::string error;
    check(funk::read_chunks(blob(file), chunks, error), "read: " + error);
    check(chunks.size() == 2 && chunks[0].tag == "ABC:" && chunks[0].data.size == 3, "first chunk");
    check(chunks[1].children.size() == 2 && chunks[1].children[0].data.data[0] == 4, "container");
    check(funk::find_chunk(chunks, "ITF:") == &chunks[1] && funk::find_chunk(chunks, "XYZ:") == nullptr, "find");
    Bytes cut(file.begin(), file.end() - 1);
    check(!funk::read_chunks(blob(cut), chunks, error), "last chunk cut short");
    Bytes junk = file;
    junk.push_back('x');
    check(!funk::read_chunks(blob(junk), chunks, error), "bytes behind the last chunk");
    Bytes badtag = file;
    badtag[3] = 'x';
    check(!funk::read_chunks(blob(badtag), chunks, error), "tag without colon");
}

RE_TEST(bitmap_table_stored) {
    funk::BitmapTable table;
    std::string error;
    check(funk::read_bitmap_table(blob(small_table()), table, error), "read: " + error);
    check(table.images.size() == 1 && table.images[0].width == 3 && table.images[0].height == 2, "size");
    check(table.images[0].pixels == Bytes({1, 2, 3, 5, 6, 7}), "rows without the padding");
    check(table.has_palette && table.palette[1] == 0xff090000u, "palette");
    auto bad = small_table();
    bad.pop_back();
    check(!funk::read_bitmap_table(blob(bad), table, error), "cut short");
}

RE_TEST(packed_lz) {
    // Two items: the literal 'a' and a reference of distance 1 and length 7 (flags 0b01000000), so eight 'a'.
    const Bytes packed = {0, 2, 0x40, 'a', 0x00, 0x04};
    Bytes in = {3};
    put32(in, static_cast<std::uint32_t>(packed.size()) + 4);
    put32(in, 8);
    in.insert(in.end(), packed.begin(), packed.end());
    Bytes out;
    std::size_t used = 0;
    std::string error;
    check(funk::read_packed(blob(in), 8, out, used, error), "unpack: " + error);
    check(out == Bytes(8, 'a') && used == in.size(), "overlapping reference repeats the byte");
    check(!funk::read_packed(blob(in), 7, out, used, error), "capacity too small");
    in[13] = 0x40;  // reference to before the start: distance 0x101
    in[14] = 0x04;
    check(!funk::read_packed(blob(in), 8, out, used, error), "reference before the start");
    in[0] = 2;
    check(!funk::read_packed(blob(in), 8, out, used, error), "method 2 is not used by the game");
}

RE_TEST_DATA(game_interface_files) {
    funk::Volume volume;
    check(volume.load(game_dir + "/RCRacers.tbv"), "RCRacers.tbv: " + volume.error());
    std::size_t tables = 0;
    std::size_t images = 0;
    for (std::size_t i = 0; i < volume.count(); ++i) {
        const std::string& name = volume.name(i);
        if (name.size() < 4 || name.substr(name.size() - 4) != ".tbb") continue;
        funk::BitmapTable table;
        std::string error;
        check(funk::read_bitmap_table(volume.data(i), table, error), name + ": " + error);
        ++tables;
        images += table.images.size();
    }
    check(tables == 106 && images == 1337, "106 tables with 1337 images, got " + std::to_string(images));
    funk::BitmapTable table;
    std::string error;
    check(funk::read_bitmap_table(volume.find("wallpaper.tbb"), table, error), "wallpaper.tbb: " + error);
    check(table.images.size() == 1 && table.images[0].width == 344 && table.images[0].height == 344, "wallpaper");
    funk::Palette palette{};
    check(funk::read_riff_palette(volume.find("mainmenu.pal"), palette, error), "mainmenu.pal: " + error);
}
