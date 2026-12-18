// The intro film (Intro.avi): Cinepak video and PCM sound in a RIFF AVI.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <vector>

#include "data/avi.h"
#include "re/test.h"

using re::test::check;

namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::uint64_t kFnvBasis = 0xcbf29ce484222325ull;

// FNV-1a over the bytes red, green, blue of every pixel: the same bytes ffmpeg writes as rgb24.
std::uint64_t hash_picture(const funk::Image& image, std::uint64_t h = kFnvBasis) {
    for (const std::uint32_t p : image.pixels)
        for (const int shift : {16, 8, 0}) h = (h ^ ((p >> shift) & 0xff)) * 0x100000001b3ull;
    return h;
}

std::uint64_t hash_samples(const std::vector<std::int16_t>& samples) {
    std::uint64_t h = kFnvBasis;
    for (const std::int16_t s : samples)
        for (const int shift : {0, 8}) h = (h ^ ((static_cast<std::uint16_t>(s) >> shift) & 0xff)) * 0x100000001b3ull;
    return h;
}

// Not every copy of the game has the film: a case then says so and returns.
bool missing(const std::string& path) {
    if (std::filesystem::exists(path)) return false;
    std::printf("skip  no %s\n", path.c_str());
    return true;
}

Bytes read_all(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return Bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// ---- a small film built here, for the cases that run without the game ----

void put16(Bytes& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>(v));
    b.push_back(static_cast<std::uint8_t>(v >> 8));
}
void put32(Bytes& b, std::uint32_t v) {
    put16(b, v & 0xffff);
    put16(b, v >> 16);
}
void put16be(Bytes& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>(v >> 8));
    b.push_back(static_cast<std::uint8_t>(v));
}
void put_tag(Bytes& b, const char* tag) {
    b.insert(b.end(), tag, tag + 4);
}

// tag, size, data and the pad byte
Bytes chunk(const char* tag, const Bytes& data) {
    Bytes b;
    put_tag(b, tag);
    put32(b, static_cast<std::uint32_t>(data.size()));
    b.insert(b.end(), data.begin(), data.end());
    if (data.size() & 1) b.push_back(0);
    return b;
}

Bytes list(const char* kind, const Bytes& body) {
    Bytes data;
    put_tag(data, kind);
    data.insert(data.end(), body.begin(), body.end());
    return chunk("LIST", data);
}

Bytes cat(std::initializer_list<Bytes> parts) {
    Bytes b;
    for (const Bytes& p : parts) b.insert(b.end(), p.begin(), p.end());
    return b;
}

Bytes stream_header(const char* type, const char* handler, std::uint32_t scale, std::uint32_t rate) {
    Bytes b;
    put_tag(b, type);
    put_tag(b, handler);
    put32(b, 0);
    put32(b, 0);
    put32(b, 0);
    put32(b, scale);
    put32(b, rate);
    b.resize(56, 0);
    return b;
}

Bytes video_format(int width, int height, int bits) {
    Bytes b;
    put32(b, 40);
    put32(b, static_cast<std::uint32_t>(width));
    put32(b, static_cast<std::uint32_t>(height));
    put16(b, 1);
    put16(b, static_cast<std::uint32_t>(bits));
    put_tag(b, "cvid");
    b.resize(40, 0);
    return b;
}

Bytes sound_format() {
    Bytes b;
    put16(b, 1);
    put16(b, 2);
    put32(b, 8000);
    put32(b, 32000);
    put16(b, 4);
    put16(b, 16);
    return b;
}

// A Cinepak chunk: id, 0, size (with the 4 bytes of the head)
Bytes cvid_chunk(unsigned id, const Bytes& body) {
    Bytes b{static_cast<std::uint8_t>(id), 0};
    put16be(b, static_cast<std::uint32_t>(body.size() + 4));
    b.insert(b.end(), body.begin(), body.end());
    return b;
}

// One frame of one strip over the whole 8x4 picture
Bytes cvid_frame(unsigned strip_id, const Bytes& chunks) {
    Bytes b{0};
    b.insert(b.end(), {0, 0, 0});
    put16be(b, 8);
    put16be(b, 4);
    put16be(b, 1);
    put16be(b, strip_id);
    put16be(b, static_cast<std::uint32_t>(chunks.size() + 12));
    put16be(b, 0);
    put16be(b, 0);
    put16be(b, 4);
    put16be(b, 8);
    b.insert(b.end(), chunks.begin(), chunks.end());
    return b;
}

// The film: two frames of 8x4 pixels at 10 fps and a little sound, one frame inside a "rec " list.
//   frame 0: V1 vectors, the left 4x4 block entry 0 (Y 100, V 10), the right one entry 1 (grey 200)
//   frame 1: inter, the left block stays, the right one is four V4 entries (indexes 0, 1, 1, 0)
Bytes small_film() {
    const Bytes v1 = cvid_chunk(0x22, {100, 100, 100, 100, 0, 10, 200, 200, 200, 200, 0, 0});
    const Bytes v4 = cvid_chunk(0x20, {10, 20, 30, 40, 0, 0, 50, 60, 70, 80, 0, 0});
    const Bytes first = cvid_frame(0x1000, cat({v4, v1, cvid_chunk(0x32, {0, 1})}));
    // blocks: skip, drawn, V4 (bits 0, 1, 1), then the four indexes
    const Bytes second = cvid_frame(0x1100, cvid_chunk(0x31, {0x60, 0, 0, 0, 0, 1, 1, 0}));
    const Bytes sound{1, 0, 0xfe, 0xff, 3, 0};  // L 1, R -2, L 3 (the last one has no partner but is whole)

    const Bytes avih(56, 0);
    const Bytes hdrl = list("hdrl", cat({chunk("avih", avih),
                                         list("strl", cat({chunk("strh", stream_header("vids", "cvid", 1, 10)),
                                                           chunk("strf", video_format(8, 4, 24))})),
                                         list("strl", cat({chunk("strh", stream_header("auds", "\0\0\0\0", 1, 8000)),
                                                           chunk("strf", sound_format())}))}));
    const Bytes movi =
        list("movi", cat({chunk("00dc", first), list("rec ", cat({chunk("01wb", sound), chunk("00dc", second)})),
                          chunk("JUNK", Bytes(3, 0))}));
    Bytes body;
    put_tag(body, "AVI ");
    const Bytes parts = cat({hdrl, movi, chunk("idx1", Bytes(16, 0))});
    body.insert(body.end(), parts.begin(), parts.end());
    return chunk("RIFF", body);
}

std::uint32_t rgb(int r, int g, int b) {
    return 0xff000000u | static_cast<std::uint32_t>(r) << 16 | static_cast<std::uint32_t>(g) << 8 |
           static_cast<std::uint32_t>(b);
}

}  // namespace

RE_TEST(avi_small_film) {
    const Bytes bytes = small_film();
    funk::AviFilm film;
    std::string error;
    check(film.open(funk::Blob{bytes.data(), bytes.size()}, error), "open: " + error);
    check(film.width() == 8 && film.height() == 4 && film.fps() == 10.0 && film.frame_count() == 2, "video header");
    check(film.audio_rate() == 8000 && film.audio_channels() == 2 && film.audio().size() == 3, "sound header");
    check(film.audio() == std::vector<std::int16_t>({1, -2, 3}), "samples");

    funk::Image image;
    check(film.next_frame(image) && image.width == 8 && image.height == 4, "frame 0: " + film.error());
    check(image.at(0, 0) == rgb(120, 90, 100) && image.at(3, 3) == rgb(120, 90, 100), "V1 block, YUV to RGB");
    check(image.at(4, 0) == rgb(200, 200, 200) && image.at(7, 3) == rgb(200, 200, 200), "second V1 block");
    check(film.next_frame(image), "frame 1: " + film.error());
    check(image.at(0, 0) == rgb(120, 90, 100), "an inter block that is skipped keeps its pixels");
    check(image.at(4, 0) == rgb(10, 10, 10) && image.at(5, 0) == rgb(20, 20, 20) && image.at(4, 1) == rgb(30, 30, 30) &&
              image.at(5, 1) == rgb(40, 40, 40),
          "V4 top left quarter is entry 0");
    check(image.at(6, 0) == rgb(50, 50, 50) && image.at(7, 1) == rgb(80, 80, 80), "top right quarter is entry 1");
    check(image.at(4, 2) == rgb(50, 50, 50) && image.at(5, 3) == rgb(80, 80, 80), "bottom left quarter is entry 1");
    check(image.at(6, 2) == rgb(10, 10, 10) && image.at(7, 3) == rgb(40, 40, 40), "bottom right quarter is entry 0");
    check(!film.next_frame(image) && film.error().empty() && film.position() == 2, "the end is not an error");
    film.rewind();
    check(film.next_frame(image) && image.at(4, 0) == rgb(200, 200, 200), "rewind starts over");
}

RE_TEST(avi_rejects_bad_files) {
    const Bytes good = small_film();
    funk::AviFilm film;
    std::string error;
    check(film.open(funk::Blob{good.data(), good.size()}, error), "good: " + error);

    // every cut: the lists and chunks are longer than what is left, or there is nothing to open
    std::size_t bad_cut = good.size();
    for (std::size_t cut = 0; cut < good.size() && bad_cut == good.size(); ++cut) {
        const bool refused = !film.open(funk::Blob{good.data(), cut}, error) && !error.empty();
        if (!refused || film.frame_count() != 0) bad_cut = cut;  // opened, or a failed open left a film behind
    }
    check(bad_cut == good.size(),
          "every cut is refused and leaves no film, first wrong cut " + std::to_string(bad_cut));

    Bytes other = good;
    other[8] = 'W';
    check(!film.open(funk::Blob{other.data(), other.size()}, error), "not an AVI");

    // damaged video: whatever the bytes say, decoding must stop with an error or give pictures, never read beyond
    std::uint32_t seed = 12345;
    for (int round = 0; round < 3000; ++round) {
        Bytes bad = good;
        for (int k = 0; k < 3; ++k) {
            seed = seed * 1664525u + 1013904223u;
            bad[(seed >> 8) % bad.size()] = static_cast<std::uint8_t>(seed >> 24);
        }
        funk::AviFilm damaged;
        funk::Image image;
        if (!damaged.open(std::move(bad), error)) continue;
        while (damaged.next_frame(image)) {
        }
    }
}

RE_TEST_DATA(avi_intro) {
    if (missing(game_dir + "/Intro.avi")) return;
    funk::AviFilm film;
    std::string error;
    check(film.load(game_dir + "/Intro.avi", error), "load: " + error);
    check(film.width() == 640 && film.height() == 480 && film.fps() == 15.0 && film.frame_count() == 560, "video");
    check(film.audio_rate() == 22050 && film.audio_channels() == 2 && film.audio().size() == 1646386, "sound");
    check(hash_samples(film.audio()) == 0x152802c38ea90a2full, "sound is the samples of ffmpeg");

    // The hashes of these pictures come from ffmpeg's Cinepak decoder (-pix_fmt rgb24): the decoding is exact.
    struct Known {
        int frame;
        std::uint64_t hash;
    };
    const Known known[] = {{0, 0xaae110e36839f325ull},   {1, 0xe7815f1728203c0aull},   {2, 0xa7b943714f95ce5eull},
                           {100, 0x5f8b826aeda3115dull}, {200, 0xd3e1f67e2b9a833cull}, {300, 0x0aa17e171e3079ffull},
                           {400, 0xa27facf46f489e1dull}, {559, 0x4bd87a07a4536325ull}};
    funk::Image image;
    std::uint64_t all = kFnvBasis;
    std::size_t next = 0;
    for (int n = 0; n < film.frame_count(); ++n) {
        if (!film.next_frame(image)) {
            check(false, "frame " + std::to_string(n) + ": " + film.error());
            break;
        }
        all = hash_picture(image, all);
        if (next < std::size(known) && known[next].frame == n) {
            check(hash_picture(image) == known[next].hash, "frame " + std::to_string(n) + " differs from ffmpeg");
            ++next;
        }
    }
    check(next == std::size(known), "all known frames seen");
    check(all == 0xf274aecfeb1dea01ull, "all frames together");
    check(!film.next_frame(image) && film.error().empty(), "the end of the film");
    film.rewind();
    check(film.next_frame(image) && hash_picture(image) == known[0].hash, "rewind");
}

RE_TEST_DATA(avi_intro_damaged) {
    if (missing(game_dir + "/Intro.avi")) return;
    const Bytes good = read_all(game_dir + "/Intro.avi");
    check(good.size() > 1000, "read the film");
    if (good.size() <= 1000) return;  // the cuts below would wrap around
    funk::AviFilm film;
    std::string error;

    // cut anywhere inside: a file that ends in a chunk is refused
    for (const std::size_t cut : {std::size_t(0), std::size_t(11), std::size_t(100), good.size() / 3, good.size() - 1})
        check(!film.open(funk::Blob{good.data(), cut}, error) && !error.empty(), "cut at " + std::to_string(cut));

    // bytes of the first frames replaced: errors are fine, reading outside is not (the sanitizer build checks that)
    std::uint32_t seed = 99;
    funk::Image image;
    for (int round = 0; round < 40; ++round) {
        Bytes bad = good;
        for (int k = 0; k < 200; ++k) {
            seed = seed * 1664525u + 1013904223u;
            bad[2000 + (seed >> 8) % 398000] = static_cast<std::uint8_t>(seed >> 24);
        }
        funk::AviFilm damaged;
        if (!damaged.open(std::move(bad), error)) continue;
        for (int n = 0; n < 20 && damaged.next_frame(image); ++n) {
        }
    }
}
