// Sounds (.wav).
#include <cstring>

#include "data/resblock.h"
#include "data/wave.h"
#include "re/test.h"

using re::test::check;

namespace {

void put16(std::vector<std::uint8_t>& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>(v));
    b.push_back(static_cast<std::uint8_t>(v >> 8));
}

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    put16(b, v & 0xffff);
    put16(b, v >> 16);
}

// The head of a 0x2c byte sound, then the samples.
std::vector<std::uint8_t> sound(const char* tag, int bits, std::uint32_t size, const std::vector<std::uint8_t>& body) {
    std::vector<std::uint8_t> b(tag, tag + 4);
    put32(b, 0x24 + size);
    b.insert(b.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
    put32(b, 16);
    put16(b, 1);
    put16(b, 1);
    put32(b, 22050);
    put32(b, 22050u * static_cast<std::uint32_t>(bits / 8));
    put16(b, static_cast<std::uint32_t>(bits / 8));
    put16(b, static_cast<std::uint32_t>(bits));
    b.insert(b.end(), {'d', 'a', 't', 'a'});
    put32(b, size);
    b.insert(b.end(), body.begin(), body.end());
    return b;
}

}  // namespace

RE_TEST(wave_pcm) {
    auto bytes = sound("RIFF", 8, 3, {10, 20, 30});
    bytes.insert(bytes.end(), {'L', 'I', 'S', 'T', 0xff});  // stray bytes behind the samples
    funk::Wave wave;
    std::string error;
    check(funk::read_wave({bytes.data(), bytes.size()}, wave, error), "read: " + error);
    check(wave.rate == 22050 && wave.channels == 1 && wave.bits == 8 && !wave.packed, "format");
    check(wave.data == std::vector<std::uint8_t>({10, 20, 30}) && wave.frames() == 3, "samples");
}

RE_TEST(wave_rejects_bad_files) {
    const auto bytes = sound("RIFF", 8, 3, {10, 20, 30});
    funk::Wave wave;
    std::string error;
    check(!funk::read_wave({bytes.data(), bytes.size() - 1}, wave, error), "samples cut short");
    check(!funk::read_wave({bytes.data(), 0x20}, wave, error), "head cut short");
    auto other = bytes;
    other[0] = 'X';
    check(!funk::read_wave({other.data(), other.size()}, wave, error), "wrong tag");
    auto adpcm = bytes;
    adpcm[0x14] = 2;  // format tag 2, not PCM
    check(!funk::read_wave({adpcm.data(), adpcm.size()}, wave, error), "not PCM");
}

// Codes 0 7 15 8 10 3 15 15 from a model of UnpackAdpcm written separately: the predictor goes 0 11 -19 -23 -41 -17
// -63 -164.
RE_TEST(wave_adpcm) {
    const std::vector<std::uint8_t> packed = {0x70, 0x8f, 0x3a, 0xff};
    std::vector<std::uint8_t> out;
    std::string error;
    check(funk::unpack_adpcm({packed.data(), packed.size()}, 16, 8, out, error), "unpack: " + error);
    const std::vector<std::int16_t> expected = {0, 11, -19, -23, -41, -17, -63, -164};
    check(out.size() == 16 && std::memcmp(out.data(), expected.data(), 16) == 0, "16 bit samples");
    check(funk::unpack_adpcm({packed.data(), packed.size()}, 8, 8, out, error), "unpack 8 bit: " + error);
    check(out == std::vector<std::uint8_t>({128, 128, 127, 127, 127, 127, 127, 127}), "8 bit samples");
    check(!funk::unpack_adpcm({packed.data(), packed.size()}, 16, 9, out, error), "more samples than codes");
    const auto file = sound("TBW1", 16, 16, packed);
    funk::Wave wave;
    check(funk::read_wave({file.data(), file.size()}, wave, error), "TBW1: " + error);
    check(wave.packed && wave.data.size() == 16 && std::memcmp(wave.data.data(), expected.data(), 16) == 0,
          "TBW1 is unpacked on reading");
}

RE_TEST_DATA(game_sounds) {
    funk::ResBlock block;
    check(block.load(game_dir + "/Data/BackYard.rbx"), "BackYard.rbx: " + block.error());
    funk::Wave wave;
    std::string error;
    check(funk::read_wave(block.find("sx_3611.wav"), wave, error), "sx_3611.wav: " + error);
    check(wave.rate == 22050 && wave.channels == 1 && wave.bits == 8 && wave.data.size() == 63600,
          "22050 Hz mono 8 bit, 63600 samples");
    funk::ResBlock main;
    check(main.load(game_dir + "/Data/main.rbx"), "main.rbx: " + main.error());
    check(funk::read_wave(main.find("sx_3058.wav"), wave, error), "sx_3058.wav: " + error);
    check(wave.channels == 1 && wave.bits == 16 && wave.block_align == 2 && wave.frames() == 816224 / 2, "mono 16 bit");
    check(funk::read_wave(main.find("sx_3012.wav"), wave, error), "sx_3012.wav: " + error);
    check(wave.channels == 2 && wave.bits == 8 && wave.block_align == 2 && wave.frames() == 251834 / 2, "stereo 8 bit");
    // the one sound with stray bytes behind its data chunk
    check(funk::read_wave(main.find("sx_3055.wav"), wave, error), "sx_3055.wav: " + error);
    check(wave.data.size() == 564992, "samples end where the data chunk ends");
}
