#ifndef BMTABLE_H
#define BMTABLE_H

#include "chaos/graph/palette.h"
#include "chaos/io/bfile.h"

// one frame of a bitmap table, SIZE 0x10
struct TableImage {
    short m_width;
    short m_height;
    short m_bytesPerPixel; // 0x04
    short m_pitch;         // 0x06
    unsigned char* m_bits; // 0x08
    unsigned int m_palette; // 0x0c
};

// the resource members in front of m_file are not rebuilt
class TBBitmapTable {
public:
    void Load(const char* p_path, int p_headerOnly);
    void LoadFrame(const char* p_path, int p_index);
    void LoadBmp(const char* p_path);
    void ApplyColorMap(TableImage* p_image, unsigned char* p_map);

    char m_unk0x00[0x18];
    TBBFile* m_file;          // 0x18, 0 = open p_path
    int m_count;              // 0x1c
    int m_bytesPerPixel;      // 0x20
    unsigned int m_flags;     // 0x24
    TableImage* m_images;     // 0x28
    TBPalette* m_palette;     // 0x2c
    unsigned char* m_colorMap; // 0x30
    int* m_offsets;           // 0x34, of each frame in the file
    void* m_relations;        // 0x38, 8 bytes per frame
    int m_version;            // 0x3c
};

int ReadImage(TBFile* p_file, TableImage* p_image, int p_version);

// hand written assembly in the original: swaps the rows top to bottom
void __cdecl FlipRows(void* p_data, unsigned int p_width, unsigned int p_height, int p_pitch);

#endif
