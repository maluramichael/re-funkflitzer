#ifndef FONTLIB_H
#define FONTLIB_H

// the parts of the library that only the fonts use, not rebuilt yet, names invented

#include "chaos/graph/palette.h"
#include "chaos/io/bfile.h"
#include "chaos/io/tbresource.h"

struct FileWriter : public TBFile {
    void WriteString(const char* p_text, int p_size); // 0x43bbc0
};

struct ChunkWriter : public TBBFile {
    bool CreateChunk(const char* p_tag); // 0x43f640
};


#endif
