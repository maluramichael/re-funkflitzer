#pragma once
// Sounds (.wav): RIFF files with 8 or 16 bit PCM, as ReadWave accepts them (src/chaos/sound/wavefile.cpp). The game
// also knows "TBW1" files, a RIFF-like head with the tag TBW1 followed by the samples packed to 4 bits each (an
// IMA-style ADPCM, UnpackWave and UnpackAdpcm, src/chaos/sound/wavefile.cpp and adpcm.cpp). The installation holds
// none of those; the unpacking is here for completeness and tested with made-up data.
#include <cstdint>
#include <string>
#include <vector>

#include "data/blob.h"

namespace funk {

struct Wave {
    std::uint16_t format_tag = 0;  // 1 = PCM
    std::uint16_t channels = 0;
    std::uint32_t rate = 0;
    std::uint32_t bytes_per_second = 0;
    std::uint16_t block_align = 0;
    std::uint16_t bits = 0;
    bool packed = false;             // the file was a TBW1 and has been unpacked
    std::vector<std::uint8_t> data;  // the samples: 8 bit unsigned or 16 bit signed little endian, channels interleaved

    std::size_t frames() const { return block_align == 0 ? 0 : data.size() / block_align; }
};

bool read_wave(Blob wav, Wave& out, std::string& error);

// The 4-bit decoder of TBW1: `samples` samples of `bits` (8 or 16) bits from `packed`, two codes per byte, the low
// nibble first. Starts with predictor 0 and step 7.
bool unpack_adpcm(Blob packed, int bits, std::size_t samples, std::vector<std::uint8_t>& out, std::string& error);

}  // namespace funk
