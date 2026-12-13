// TBBitmapTable: loading the frames of a table from its own format or from a .bmp file
// NO-EH (the original has no unwind tables here)
#include "chaos/graph/bmtable.h"
#include "chaos/misc/error.h"
#include "chaos/misc/memory.h"

#include <string.h>
#include <windows.h>

// FUNCTION: RCRACERS 0x0044a480
void TBBitmapTable::Load(const char* p_path, int p_headerOnly)
{
    TBBFile file;
    TBBFile* stream = &file;

    if (m_file) {
        stream = m_file;
    }
    else if (!file.Open(p_path, "rb")) {
        return;
    }

    TableImage* images;

    if (!stream->FindChunk("INF:", 0) && !stream->FindChunk("BMP:", 0)) {
        goto bad;
    }

    {
        unsigned int value;
        stream->Read(&value, 2);
        m_version = (unsigned short) value;
    }

    if (m_version > 1001 || m_version == 0x4e49) {
        goto bad;
    }

    {
        unsigned int count;
        stream->Read(&count, 2);
        m_count = (unsigned short) count;
    }
    images = (TableImage*) AllocMemory(m_count * sizeof(TableImage), 1);

    if (images) {
        m_images = images;

        if (m_version > 1000) {
            unsigned int depth;
            stream->Read(&depth, 2);
            m_bytesPerPixel = (unsigned short) depth >> 3;
        }
        else {
            m_bytesPerPixel = 1;
        }

        if (m_bytesPerPixel == 1 && !(m_flags & 8)) {
            m_palette = new TBPalette(0, 0);
        }

        int i;

        for (i = 0; i < m_count; i++) {
            images[i].m_bytesPerPixel = m_bytesPerPixel;

            if (m_palette) {
                images[i].m_palette = m_palette->m_handle;
            }
        }

        if (!(m_flags & 0x20)) {
            if ((m_offsets = (int*) AllocMemory(m_count * 4, 0)) != 0) {
                stream->Read(m_offsets, m_count * 4);
            }
            else {
                stream->Seek(m_count * 4, 1);
            }
        }
        else {
            stream->Seek(m_count * 4, 1);
        }

        if (m_version > 1000) {
            for (i = 0; i < m_count; i++) {
                unsigned int width;
                unsigned int height;
                stream->Read(&width, 2);
                images->m_width = width;
                stream->Read(&height, 2);
                images->m_height = height;
                images++;
            }

            images = m_images;
        }

        if (m_version > 1000 && m_palette && stream->FindChunk("PAL:", 0)) {
            unsigned char colors[0x400];
            stream->Read(colors, sizeof(colors));
            TBPalette* palette = m_palette;
            memcpy(palette->m_colors, colors, sizeof(colors));
            palette->Update();
        }

        if (m_version > 1000 && !(m_flags & 0x10) && stream->FindChunk("MAP:", 0)) {
            m_colorMap = (unsigned char*) AllocMemory(0x100, 0);
            stream->Read(m_colorMap, 0x100);
        }

        if (m_version > 1000 && (m_flags & 0x40) && stream->FindChunk("REL:", 0)) {
            m_relations = AllocMemory(m_count * 8, 0);
            stream->Read(m_relations, m_count * 8);
        }

        if (!p_headerOnly) {
            if (m_version > 1000 && !stream->FindChunk("BMP:", 0)) {
                goto bad;
            }

            int loaded = 0;

            for (i = m_count; i; i--) {
                loaded += ReadImage(stream, images, m_version);

                if ((m_flags & 4) && m_colorMap) {
                    ApplyColorMap(images, m_colorMap);
                }

                images++;
            }

            if (loaded == m_count) {
                g_lastError = 0;
            }
        }
        else {
            g_lastError = 0;
        }

        if (m_version <= 1000 && (m_flags & 0x40) && stream->FindChunk("REL:", 0)) {
            m_relations = AllocMemory(m_count * 8, 0);
            stream->Read(m_relations, m_count * 8);
        }
    }

    file.Close();
    return;

bad:
    g_lastError = 2;
    file.Close();
}

// FUNCTION: RCRACERS 0x0044a840
void TBBitmapTable::LoadFrame(const char* p_path, int p_index)
{
    TBBFile file;
    TBBFile* stream = &file;

    if (p_index < 0 || p_index >= m_count) {
        g_lastError = 10;
        return;
    }

    TableImage* image = &m_images[p_index];

    if (image->m_bits) {
        return;
    }

    if (m_file) {
        stream = m_file;
    }
    else if (!file.Open(p_path, "rb")) {
        return;
    }

    if (m_offsets) {
        stream->Seek(m_offsets[p_index], 0);
    }
    else {
        int offset;
        stream->Seek(p_index * 4 + 0xe, 0);
        stream->Read(&offset, 4);
        stream->Seek(offset, 0);
    }

    if (ReadImage(stream, image, m_version)) {
        g_lastError = 0;

        if ((m_flags & 4) && m_colorMap) {
            ApplyColorMap(image, m_colorMap);
        }
    }

    if (m_palette) {
        image->m_palette = m_palette->m_handle;
    }

    file.Close();
}

// FUNCTION: RCRACERS 0x0044a950
int ReadImage(TBFile* p_file, TableImage* p_image, int p_version)
{
    short value;
    p_file->Read(&value, 2);
    p_image->m_width = value;
    p_file->Read(&value, 2);

    int pitch = (p_image->m_bytesPerPixel * p_image->m_width + 3) & ~3;
    int size = value * pitch;
    p_image->m_height = value;
    unsigned char* data = (unsigned char*) AllocMemory(size, 0);
    p_image->m_bits = data;
    p_image->m_pitch = pitch;

    if (!data) {
        memset(p_image, 0, sizeof(TableImage));
        return 0;
    }

    int length = p_file->ReadPacked(&p_image->m_bits, size, p_version > 1000 ? 0 : 1);

    if (pitch != p_image->m_width && size != length) {
        unsigned char* source = &p_image->m_bits[length - 1];
        unsigned char* dest = p_image->m_bits + p_image->m_height * pitch - 1;

        for (int y = p_image->m_height; y; y--) {
            int x;

            for (x = pitch - p_image->m_width; x; x--) {
                *dest-- = 0;
            }

            for (x = p_image->m_width; x; x--) {
                *dest-- = *source--;
            }
        }
    }

    return 1;
}

// FUNCTION: RCRACERS 0x0044aa30
void TBBitmapTable::LoadBmp(const char* p_path)
{
    BITMAPFILEHEADER header;
    TBFile unused;
    int isCore = 0;
    TBBFile file;
    TBBFile* stream = &file;

    if (m_file) {
        stream = m_file;
    }
    else if (!file.Open(p_path, "rb")) {
        return;
    }

    BITMAPINFOHEADER info;
    int is24;
    TableImage* image;

    if (!stream->Read(&header, sizeof(header))) {
        goto bad;
    }

    if (header.bfType != 0x4d42) {
        stream->Seek(0, 0);
    }

    if (!stream->Read(&info, sizeof(info))) {
        goto bad;
    }

    if (info.biSize == sizeof(BITMAPCOREHEADER)) {
        BITMAPCOREHEADER core = *(BITMAPCOREHEADER*) &info;
        info.biSize = sizeof(info);
        info.biWidth = core.bcWidth;
        info.biHeight = core.bcHeight;
        info.biPlanes = core.bcPlanes;
        info.biBitCount = core.bcBitCount;
        info.biCompression = 0;
        info.biSizeImage = 0;
        info.biXPelsPerMeter = 0;
        info.biYPelsPerMeter = 0;
        info.biClrUsed = 0;
        info.biClrImportant = 0;
        stream->Seek(-0x1c, 1);
        isCore = 1;
    }

    is24 = info.biBitCount == 24;

    if (is24) {
        info.biBitCount = 16;
    }

    if (info.biPlanes != 1 || (info.biBitCount != 8 && info.biBitCount != 16)) {
        goto bad;
    }

    image = (TableImage*) AllocMemory(sizeof(TableImage), 1);

    if (image) {
        int pitch = ((info.biBitCount >> 3) * info.biWidth + 3) & ~3;
        image->m_bits = (unsigned char*) AllocMemory(pitch * info.biHeight, 0);

        if (!image->m_bits) {
            file.Close();
            FreeMemory(image);
            return;
        }

        m_count = 1;
        m_images = image;
        m_bytesPerPixel = info.biBitCount >> 3;
        image->m_width = info.biWidth;
        image->m_height = info.biHeight;
        image->m_pitch = pitch;
        image->m_bytesPerPixel = m_bytesPerPixel;

        int colors = info.biClrUsed;

        if (!colors && info.biBitCount <= 8) {
            colors = 1 << info.biBitCount;
        }

        if (m_bytesPerPixel == 1 && !(m_flags & 8)) {
            PALETTEENTRY entries[256];
            memset(entries, 0, sizeof(entries));

            for (int i = 0; i < 256; i++) {
                unsigned char blue;
                unsigned char green;
                unsigned char red;
                stream->Read(&blue, 1);
                entries[i].peBlue = blue;
                stream->Read(&green, 1);
                entries[i].peGreen = green;
                stream->Read(&red, 1);
                entries[i].peRed = red;

                if (!isCore) {
                    stream->Seek(1, 1);
                }
            }

            m_palette = new TBPalette(entries, 0, 256);
            image->m_palette = m_palette->m_handle;
        }
        else {
            if (isCore) {
                stream->Seek(colors * 3, 1);
            }
            else {
                stream->Seek(colors * 4, 1);
            }
        }

        unsigned short* pixel = (unsigned short*) image->m_bits;

        if (!is24) {
            stream->Read(pixel, image->m_pitch * image->m_height);
        }
        else {
            int padding = ((image->m_width * 3 + 3) & ~3) - image->m_width * 3;

            for (int y = image->m_height; y; y--) {
                for (int x = image->m_pitch / 2; x; x--) {
                    unsigned char blue;
                    unsigned char green;
                    unsigned char red;
                    stream->Read(&blue, 1);
                    *pixel = blue >> 3;
                    stream->Read(&green, 1);
                    *pixel |= (green & 0xfff8) << 2;
                    stream->Read(&red, 1);
                    *pixel |= (red & 0xfff8) << 7;
                    pixel++;
                }

                stream->Seek(padding, 1);
            }
        }

        FlipRows(image->m_bits, image->m_bytesPerPixel * image->m_width, image->m_height, image->m_pitch);
        file.Close();
        g_lastError = 0;
        return;
    }

    file.Close();
    return;

bad:
    g_lastError = 2;
    file.Close();
}
