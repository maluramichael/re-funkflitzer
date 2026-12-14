// BMP.CPP: images in the game's own format
#include "chaos/common.h"
#include "chaos/graph/bitmap.h"

#include <string.h>
#include <windows.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\graph\\BMP.CPP"

// GLOBAL: RCRACERS 0x010e0288
unsigned char g_unpackStorage[0x10000];

// GLOBAL: RCRACERS 0x0046d9a0
UnpackBuffer g_unpackBuffer = {sizeof(g_unpackStorage), g_unpackStorage};

// FUNCTION: RCRACERS 0x0044e910
void Bitmap::CopyTo(void* p_dest) const
{
    const void* data = GetData();
    unsigned int size = m_height * m_width;

    if (m_packed) {
        UnpackBuffer saved = g_unpackBuffer;
        g_unpackBuffer.m_data = (unsigned char*) p_dest;
        g_unpackBuffer.m_capacity = size;

        if (Unpack(m_packed, (const PackedData*) data, &g_unpackBuffer) != size) {
            Assert(SOURCE_FILE, 34, "", 1);
        }

        g_unpackBuffer = saved;
    }
    else {
        memcpy(p_dest, data, size);
    }
}

inline void SetBox(Rect& p_rect, const Point& p_origin, int p_w, int p_h)
{
    (Point&) p_rect = p_origin;
    p_rect.right = p_rect.x + p_w;
    p_rect.bottom = p_rect.y + p_h;
}

// FUNCTION: RCRACERS 0x0044e9b0
void Bitmap::Draw(const Point& p_position, const Size* p_size) const
{
    Rect rect;
    unsigned short width = m_width;
    if (!width) {
        return;
    }

    unsigned short height = m_height;
    if (!height) {
        return;
    }

    rect.x = p_position.x;
    rect.y = p_position.y;

    rect.right = p_position.x;
    rect.bottom = p_position.y;
    if (p_size) {
        rect.right += p_size->width;
        rect.bottom += p_size->height;
    } else {
        rect.right += width;
        rect.bottom += height;
    }

    if (!g_screen.ClipRect(&rect)) {
        return;
    }

    if (m_packed) {
        if ((m_packed & 0xf) == 0xd) {
            unsigned char type = m_packed >> 4;

            if (type) {
                Unpack(type, GetData(), &g_unpackBuffer);
                Bitmap image;
                image = *this;
                image.SetData(g_unpackBuffer.m_data);

                if (p_size) {
                    g_screen.DrawRunsPart(&image, p_position.x, p_position.y, p_size->width, p_size->height);
                }
                else {
                    g_screen.DrawRuns(&image, p_position.x, p_position.y);
                }
            }
            else {
                if (p_size) {
                    g_screen.DrawRunsPart(this, p_position.x, p_position.y, p_size->width, p_size->height);
                }
                else {
                    g_screen.DrawRuns(this, p_position.x, p_position.y);
                }
            }
        }
        else {
            Unpack(m_packed, GetData(), &g_unpackBuffer);
            Bitmap image;
                image = *this;
            image.SetData(g_unpackBuffer.m_data);

            if (p_size) {
                g_screen.DrawPlainPart(&image, p_position.x, p_position.y, p_size->width, p_size->height);
            }
            else {
                g_screen.DrawPlain(&image, p_position.x, p_position.y);
            }
        }
    }
    else {
        if (p_size) {
            g_screen.DrawPlainPart(this, p_position.x, p_position.y, p_size->width, p_size->height);
        }
        else {
            g_screen.DrawPlain(this, p_position.x, p_position.y);
        }
    }
}

// FUNCTION: RCRACERS 0x0044ebf0
void Bitmap::DrawTinted(const Point& p_position, unsigned short p_color, const Size* p_size) const
{
    Rect rect;

    rect.x = p_position.x;
    rect.y = p_position.y;

    rect.right = p_position.x;
    rect.bottom = p_position.y;
    if (p_size) {
        rect.right += p_size->width;
        rect.bottom += p_size->height;
    } else {
        rect.right += m_width;
        rect.bottom += m_height;
    }

    if (!g_screen.ClipRect(&rect)) {
        return;
    }

    const PackedData* data = GetData();

    if (m_packed) {
        if ((m_packed & 0xf) == 0xd) {
            unsigned char type = m_packed >> 4;

            if (type) {
                Bitmap image = *this;
                Unpack(type, data, &g_unpackBuffer);
                image.SetData(g_unpackBuffer.m_data);
                g_screen.DrawRunsTinted(&image, p_position.x, p_position.y, p_color, p_size->width, p_size->height);
            }
            else {
                g_screen.DrawRunsTinted(this, p_position.x, p_position.y, p_color, p_size->width, p_size->height);
            }
        }
        else {
            Bitmap image = *this;
            Unpack(m_packed, data, &g_unpackBuffer);
            image.SetData(g_unpackBuffer.m_data);
            g_screen.DrawTinted(&image, p_position.x, p_position.y, p_color, p_size->width, p_size->height);
        }
    }
    else {
        g_screen.DrawTinted(this, p_position.x, p_position.y, p_color, p_size->width, p_size->height);
    }
}

// FUNCTION: RCRACERS 0x0044edc0
void Bitmap::DrawMasked(const Point& p_position, const Bitmap* p_mask) const
{
    Rect rect;
    (Point&) rect = p_position;
    rect.right = m_width;
    rect.right += rect.x;
    rect.bottom = m_height;
    rect.bottom += rect.y;

    if (!g_screen.ClipRect(&rect)) {
        return;
    }

    Bitmap image = *this;
    Bitmap mask = *p_mask;
    const PackedData* maskData = (const PackedData*) ((const char*) p_mask + mask.m_offset);
    const PackedData* data = (const PackedData*) ((const char*) this + image.m_offset);
    UnpackBuffer buffer = g_unpackBuffer;

    if (mask.m_packed) {
        unsigned int maskSize = GetUnpackedSize(mask.m_packed, maskData);

        if (maskSize + GetUnpackedSize(image.m_packed, data) <= sizeof(g_unpackStorage)) {
            g_unpackBuffer.m_data = g_unpackStorage + maskSize;
            g_unpackBuffer.m_capacity = sizeof(g_unpackStorage) - maskSize;
        }
        else {
            buffer.m_data = new unsigned char[maskSize];
            buffer.m_capacity = maskSize;
        }

        Unpack(mask.m_packed, maskData, &buffer);
        maskData = (const PackedData*) buffer.m_data;
    }

    mask.SetData(maskData);

    if (image.m_packed) {
        if ((image.m_packed & 0xf) == 0xd) {
            unsigned char type = image.m_packed >> 4;

            if (type) {
                Unpack(type, data, &g_unpackBuffer);
                data = (const PackedData*) g_unpackBuffer.m_data;
            }

            image.SetData(data);
            g_screen.DrawRunsMasked(&image, &mask, p_position.x, p_position.y);
        }
        else {
            Unpack(image.m_packed, data, &g_unpackBuffer);
            image.SetData(g_unpackBuffer.m_data);
            g_screen.DrawMasked(&image, &mask, p_position.x, p_position.y);
        }
    }
    else {
        image.SetData(data);
        g_screen.DrawMasked(&image, &mask, p_position.x, p_position.y);
    }

    if (buffer.m_data != g_unpackStorage) {
        delete buffer.m_data;
    }

    g_unpackBuffer.m_data = g_unpackStorage;
    g_unpackBuffer.m_capacity = sizeof(g_unpackStorage);
}

// FUNCTION: RCRACERS 0x0044efd0
Bitmap* BitmapSet::GetFrame(int p_index)
{
    return &m_frames[p_index];
}

// entries 10 to 244, the rest belongs to Windows
inline int Distance(int p_r, int p_g, int p_b, const PALETTEENTRY& p_e)
{
    int r = p_r - p_e.peRed;
    int g = p_g - p_e.peGreen;
    int b = p_b - p_e.peBlue;
    return r * r + g * g + b * b;
}

// FUNCTION: RCRACERS 0x0044efe0
int FindColor(const PALETTEENTRY* p_palette, const unsigned char* p_rgb)
{
    int best = 0x30000;
    int index;
    int i = 10;
    int red = p_rgb[0];
    int green = p_rgb[1];
    int blue = p_rgb[2];

    for (; i < 245; i++) {
        int distance = Distance(red, green, blue, p_palette[i]);

        if (distance < best) {
            best = distance;
            index = i;
        }
    }

    return index;
}
