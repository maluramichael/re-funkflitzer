#include "data/wave.h"

#include <cstring>

namespace funk {
namespace {

constexpr std::size_t kHead = 0x2c;  // RIFF, size, WAVE, "fmt ", 16, 16 bytes of format, "data", size
constexpr std::uint32_t kRiff = 0x46464952;
constexpr std::uint32_t kWave = 0x45564157;
constexpr std::uint32_t kFmt = 0x20746d66;
constexpr std::uint32_t kData = 0x61746164;
constexpr std::uint32_t kTbw1 = 0x31574254;  // "TBW1"

const std::int16_t kIndexSteps[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
const std::uint16_t kSteps[89] = {
    7,    8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,   28,
    31,   34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,  118,
    130,  143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,  494,
    544,  598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878, 2066,
    2272, 2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845, 8630,
    9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};

template <class T>
T read(Blob b, std::size_t at) {
    T v{};
    std::memcpy(&v, b.data + at, sizeof(v));
    return v;
}

}  // namespace

bool unpack_adpcm(Blob packed, int bits, std::size_t samples, std::vector<std::uint8_t>& out, std::string& error) {
    if (bits != 8 && bits != 16) {
        error = "ADPCM needs 8 or 16 bits";
        return false;
    }
    if (samples > packed.size * 2) {
        error = "packed samples beyond the end";
        return false;
    }
    out.clear();
    out.reserve(samples * (bits / 8));
    int predicted = 0;
    int index = 0;
    int step = kSteps[0];
    for (std::size_t i = 0; i < samples; ++i) {
        const int code = (i % 2 == 0) ? (packed.data[i / 2] & 0xf) : (packed.data[i / 2] >> 4);
        // AdpcmState and UnpackAdpcm: the difference is built from the step and the three low bits of the code
        int difference = step >> 3;
        if ((code & 4) != 0) difference += step;
        if ((code & 2) != 0) difference += step >> 1;
        if ((code & 1) != 0) difference += step >> 2;
        if ((code & 8) != 0) difference = -difference;
        predicted += difference;
        if (predicted > 32767) predicted = 32767;
        if (predicted < -32768) predicted = -32768;
        if (bits == 16) {
            out.push_back(static_cast<std::uint8_t>(predicted));
            out.push_back(static_cast<std::uint8_t>(predicted >> 8));
        } else {
            out.push_back(static_cast<std::uint8_t>((predicted >> 8) ^ 0x80));
        }
        index += kIndexSteps[code];
        if (index < 0) index = 0;
        if (index > 88) index = 88;
        step = kSteps[index];
    }
    return true;
}

bool read_wave(Blob wav, Wave& out, std::string& error) {
    out = {};
    if (wav.size < kHead) {
        error = "sound too short";
        return false;
    }
    const auto tag = read<std::uint32_t>(wav, 0);
    if ((tag != kRiff && tag != kTbw1) || read<std::uint32_t>(wav, 8) != kWave ||
        read<std::uint32_t>(wav, 0x0c) != kFmt || read<std::uint32_t>(wav, 0x10) != 16 ||
        read<std::uint32_t>(wav, 0x24) != kData) {
        error = "not a sound";
        return false;
    }
    out.format_tag = read<std::uint16_t>(wav, 0x14);
    out.channels = read<std::uint16_t>(wav, 0x16);
    out.rate = read<std::uint32_t>(wav, 0x18);
    out.bytes_per_second = read<std::uint32_t>(wav, 0x1c);
    out.block_align = read<std::uint16_t>(wav, 0x20);
    out.bits = read<std::uint16_t>(wav, 0x22);
    const std::size_t size = read<std::uint32_t>(wav, 0x28);
    if (out.format_tag != 1 || (out.bits != 8 && out.bits != 16) || out.channels == 0 ||
        out.block_align != out.channels * out.bits / 8) {
        error = "only 8 and 16 bit PCM is supported";
        return false;
    }
    const Blob body{wav.data + kHead, wav.size - kHead};
    if (tag == kRiff) {
        // Chunks behind the data (LIST, cue, smpl and some stray bytes) are ignored.
        if (size > body.size) {
            error = "samples beyond the end";
            return false;
        }
        out.data.assign(body.data, body.data + size);
        return true;
    }
    // TBW1: the size is that of the unpacked samples, a sample takes half a byte
    out.packed = true;
    return unpack_adpcm(body, out.bits, size / (out.bits / 8), out.data, error);
}

}  // namespace funk
