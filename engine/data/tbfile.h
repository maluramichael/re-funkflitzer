#pragma once
// The interface files in RCRacers.tbv: chunk files of the TB library (TBFile::FindChunk, src/chaos/io) and RIFF
// palettes. A chunk is a four character tag ending in ':', a 32-bit size and the data. A size with bit 31 set marks a
// container whose data is more chunks (ITF:). Every file is a list of chunks.
//   .tbb  INF: PAL: REL: BMP:  bitmap table, read completely (TBBitmapTable::Load, src/chaos/graph/bmtable.cpp)
//   .tbi  ITF:{INF: BTN:...}   interface layout, .tba/.anm  ANM: animation, .tbf  TBF: font or form: only the chunk
//   structure is read, the contents of the chunks are kept as bytes
#include <cstdint>
#include <string>
#include <vector>

#include "data/bitmap.h"
#include "data/blob.h"

namespace funk {

struct Chunk {
    std::string tag;              // e.g. "INF:"
    Blob data;                    // inside the file it was read from
    std::vector<Chunk> children;  // of a container
};

// All chunks of a file; the last one must end exactly at the end of the file.
bool read_chunks(Blob file, std::vector<Chunk>& out, std::string& error);

// The first chunk with `tag`, or nullptr.
const Chunk* find_chunk(const std::vector<Chunk>& chunks, const std::string& tag);

struct BitmapTable {
    int version = 0;  // 1001
    int bits_per_pixel = 0;
    std::vector<IndexedImage> images;  // 8 bit only, rows without the padding of the file
    bool has_palette = false;
    Palette palette{};
};

// A .tbb file. Images with other than 8 bits per pixel are refused.
bool read_bitmap_table(Blob file, BitmapTable& out, std::string& error);

// TBFile::ReadPacked 0x44b410 in the form the bitmap tables use: method byte, packed size + 4, unpacked size, data.
// Method 0 is stored, method 3 is the LZ of Decompress 0x44b610. `used` is how many bytes were read.
bool read_packed(Blob in, std::size_t capacity, std::vector<std::uint8_t>& out, std::size_t& used, std::string& error);

// A palette of the form RIFF "PAL " with a "data" chunk: version 0x300, 256 entries.
bool read_riff_palette(Blob file, Palette& out, std::string& error);

}  // namespace funk
