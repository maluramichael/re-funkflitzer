#pragma once
// LZO1X decompression, the packing of the game's images and models (Unpack, src/chaos/io/unpack.cpp). Written from
// the description of the stream format, like src/lzo.cpp, and checks every read and write against the bounds.
#include <cstdint>
#include <vector>

#include "data/blob.h"

namespace funk {

enum class LzoResult { Ok, InputOverrun, OutputOverrun, LookbehindOverrun, InputNotConsumed };

// Unpacks into out, which must already have the unpacked size; written receives the bytes produced.
LzoResult lzo1x_decompress(Blob in, std::vector<std::uint8_t>& out, std::size_t& written);

const char* to_string(LzoResult result);

}  // namespace funk
