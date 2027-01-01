// Readers of the file formats, without game data.
#include <cstring>
#include <filesystem>
#include <fstream>

#include "data/bitmap.h"
#include "data/lzo.h"
#include "data/resblock.h"
#include "gfx/view.h"
#include "re/test.h"
#include "small_files.h"

using re::test::check;

namespace {

std::vector<std::uint8_t> bytes(std::initializer_list<int> list) {
    std::vector<std::uint8_t> out;
    for (int v : list) out.push_back(static_cast<std::uint8_t>(v));
    return out;
}

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

}  // namespace

RE_TEST(lzo_literals_and_match) {
    // 4 literals "abcd", a near match of 4 bytes 4 back (op 0x6c), end marker
    const auto in = bytes({17 + 4, 'a', 'b', 'c', 'd', 0x6c, 0x00, 0x11, 0x00, 0x00});
    std::vector<std::uint8_t> out(8);
    std::size_t written = 0;
    const auto result = funk::lzo1x_decompress({in.data(), in.size()}, out, written);
    check(result == funk::LzoResult::Ok, std::string("result ") + funk::to_string(result));
    check(written == 8 && std::memcmp(out.data(), "abcdabcd", 8) == 0, "abcdabcd");
}

RE_TEST(lzo_rejects_overruns) {
    const auto in = bytes({17 + 4, 'a', 'b', 'c', 'd', 0x6c, 0x00, 0x11, 0x00, 0x00});
    std::vector<std::uint8_t> small(6);
    std::size_t written = 0;
    check(funk::lzo1x_decompress({in.data(), in.size()}, small, written) == funk::LzoResult::OutputOverrun,
          "output too small");
    std::vector<std::uint8_t> out(8);
    check(funk::lzo1x_decompress({in.data(), 6}, out, written) == funk::LzoResult::InputOverrun, "input cut short");
    // a match 9 bytes back after only 4 bytes of output
    const auto far = bytes({17 + 4, 'a', 'b', 'c', 'd', 0x60, 0x01, 0x11, 0x00, 0x00});
    check(funk::lzo1x_decompress({far.data(), far.size()}, out, written) == funk::LzoResult::LookbehindOverrun,
          "match before the start");
}

RE_TEST(resblock_finds_entries) {
    std::vector<std::uint8_t> b;
    put32(b, 0x0ba99a9e);
    put32(b, 2);
    const char* names[2] = {"A.BMX", "TRACK.PLX"};
    for (int i = 0; i < 2; ++i) {
        char name[12] = {};
        std::memcpy(name, names[i], std::strlen(names[i]));
        b.insert(b.end(), name, name + 12);
        put32(b, 8 + 2 * 16 + static_cast<std::uint32_t>(i) * 7);
    }
    put32(b, 3);
    b.insert(b.end(), {'x', 'y', 'z'});
    put32(b, 3);
    b.insert(b.end(), {'p', 'l', 'x'});
    funk::ResBlock block;
    check(block.parse(b), "parse: " + block.error());
    check(block.count() == 2, "two entries");
    const funk::Blob plx = block.find("track.plx");
    check(plx && plx.size == 3 && std::memcmp(plx.data, "plx", 3) == 0, "lower-case name finds TRACK.PLX");
    check(!block.find("missing.bmx"), "missing entry");
    b[8 + 12] = 0xff;  // offset of the first entry far behind the end
    check(!block.parse(b), "entry beyond the end is rejected");
}

// load() from a file, the way every archive of the game is read. The last entry ends at the end of the file, so a
// read that stops short leaves it behind the end.
RE_TEST(resblock_load_reads_the_whole_file) {
    namespace fs = std::filesystem;
    const fs::path folder = fs::temp_directory_path() / "funkflitzer_resblock_load";
    fs::remove_all(folder);
    fs::create_directories(folder);
    const std::string path = (folder / "small.rbx").string();
    const funk::test::Bytes last{7, 8, 9};
    const funk::test::Bytes file = funk::test::small_resblock({{"A.PLX", funk::test::Bytes(16, 1)}, {"B.BMX", last}});
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(file.data()),
                                                static_cast<std::streamsize>(file.size()));
    funk::ResBlock block;
    // The result first: the message is put together before or after the call, as the compiler likes.
    const bool loaded = block.load(path);
    check(loaded, "load: " + block.error());
    const funk::Blob found = block.find("b.bmx");
    check(block.count() == 2 && found.size == last.size() && std::memcmp(found.data, last.data(), last.size()) == 0,
          "both entries, the last one up to the end of the file");
    const bool missing = block.load((folder / "missing.rbx").string());
    check(!missing && block.error().find("cannot open") != std::string::npos, "a missing file: " + block.error());
    const bool a_folder = block.load(folder.string());
    check(!a_folder && block.count() == 0, "a folder is no archive: " + block.error());
    std::ofstream(folder / "empty.rbx", std::ios::binary).close();
    const bool empty = block.load((folder / "empty.rbx").string());
    check(!empty, "an empty file is no archive: " + block.error());
    fs::remove_all(folder);
}

RE_TEST(view_is_clamped_to_the_backdrop) {
    funk::IndexedImage backdrop;
    backdrop.width = 4;
    backdrop.height = 2;
    backdrop.pixels = {0, 1, 2, 3, 4, 5, 6, 7};
    funk::Palette palette{};
    for (std::size_t i = 0; i < palette.size(); ++i) palette[i] = 0xFF000000u | static_cast<std::uint32_t>(i);
    // 2x1 window centred far right: pushed back to the last two columns
    funk::Image v = funk::render_view(backdrop, palette, 2, 1, 100, 0);
    check(v.at(0, 0) == (0xFF000000u | 2) && v.at(1, 0) == (0xFF000000u | 3), "clamped right");
    // larger than the backdrop: centred, black around it
    v = funk::render_view(backdrop, palette, 6, 4, 0, 0);
    check(v.at(0, 0) == 0xFF000000u && v.at(1, 1) == (0xFF000000u | 0) && v.at(4, 2) == (0xFF000000u | 7),
          "centred with border");
}

namespace {

// A bitmap set with one frame of the given packing and data.
std::vector<std::uint8_t> one_frame_set(int width, int height, int packed, const std::vector<std::uint8_t>& data) {
    std::vector<std::uint8_t> b;
    put32(b, 1);
    put32(b, static_cast<std::uint32_t>(width));
    put32(b, static_cast<std::uint32_t>(height));
    put32(b, 0x10);  // data right behind the frame header
    put32(b, 0);     // origin
    put32(b, static_cast<std::uint32_t>(width) | (static_cast<std::uint32_t>(height) << 16));
    put32(b, static_cast<std::uint32_t>(packed) << 16);
    b.insert(b.end(), data.begin(), data.end());
    return b;
}

}  // namespace

RE_TEST(bitmap_run_length_frame) {
    // line 1: 2 transparent (colour 0 repeated), literal 7 8, a run of 3 x 9 ends the line; line 2: 1 literal, end
    const auto runs = bytes({0x82, 0x00, 0x02, 7, 8, 0x83, 9, 0x00, 0x01, 5, 0x00});
    const auto set = one_frame_set(7, 2, 0xd, runs);
    funk::IndexedImage image;
    std::string error;
    check(funk::decode_frame({set.data(), set.size()}, 0, image, error), "decode: " + error);
    check(image.width == 7 && image.height == 2 && image.packing == 0xd, "size and packing");
    const std::vector<std::uint8_t> expected = {0, 0, 7, 8, 9, 9, 9, 5, 0, 0, 0, 0, 0, 0};
    check(image.pixels == expected, "line 1 is 0 0 7 8 9 9 9, line 2 is 5 then transparent");
}

RE_TEST(bitmap_run_length_frame_rejects_bad_runs) {
    funk::IndexedImage image;
    std::string error;
    auto decode = [&](int width, const std::vector<std::uint8_t>& runs) {
        const auto set = one_frame_set(width, 1, 0xd, runs);
        return funk::decode_frame({set.data(), set.size()}, 0, image, error);
    };
    check(!decode(2, bytes({0x83, 1, 0x00})), "run past the width");
    check(!decode(4, bytes({0x03, 1, 2})), "literals cut short");
    check(!decode(4, bytes({0x82})), "colour byte missing");
    check(!decode(4, bytes({0x82, 1})), "line end missing");
}
