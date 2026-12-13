#ifndef BITMAP_H
#define BITMAP_H

#include "chaos/graph/surface.h"
#include "chaos/io/unpack.h"

// header of an 8 bit image, the data follows somewhere behind it, SIZE 0x10
struct Bitmap {
    void CopyTo(void* p_dest) const;
    void Draw(const Point& p_position, const Size* p_size) const;
    void DrawTinted(const Point& p_position, unsigned short p_color, const Size* p_size) const;
    void DrawMasked(const Point& p_position, const Bitmap* p_mask) const;

    const PackedData* GetData() const { return (const PackedData*) ((const char*) this + m_offset); }

    void SetData(const void* p_data) { m_offset = (const char*) p_data - (const char*) this; }

    int m_offset;            // 0x00, of the data, from the header
    unsigned short m_originX; // 0x04, position on the screen it was cut from
    unsigned short m_originY; // 0x06
    unsigned short m_width;  // 0x08
    unsigned short m_height; // 0x0a
    unsigned short m_unk0x0c; // 0x0c
    unsigned short m_packed; // 0x0e, 0 = plain pixels, low nibble 0xd = runs, packed with type m_packed >> 4
};

// decompression target of Bitmap, also used for textures
extern UnpackBuffer g_unpackBuffer;

// a header of 0xc bytes followed by one Bitmap per frame
struct BitmapSet {
    Bitmap* GetFrame(int p_index);

    int m_count;        // 0x00
    int m_width;        // 0x04, of the pictures the frames were cut from
    int m_height;       // 0x08
    Bitmap m_frames[1]; // 0x0c
};

#endif
