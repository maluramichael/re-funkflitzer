// Fonts of the library: loading, building from a Windows font, saving, measuring and drawing.
// Method names invented.
// NO-EH

#define TBPALETTE_DESTRUCTOR

#include <windows.h>
#include <stdio.h>

#include "chaos/graph/fontlib.h"
#include "chaos/graph/tbpalette.h"
#include "chaos/graph/tbfont.h"
#include "chaos/misc/error.h"
#include "chaos/misc/memory.h"
#include "shell/windowlib.h"

struct WinBuffer;
extern WinBuffer* g_winBuffer; // 0x10dbec8

void __cdecl Trace(const char* p_text); // 0x4033d0, empty

void __fastcall DrawGlyphBits8(unsigned char* p_dest, int p_destSkip, int p_width, int p_rows, const int* p_bits,
                               int p_bitsSkip, int p_shift, unsigned char p_color);
void __fastcall DrawGlyphBits16(unsigned short* p_dest, int p_destSkip, int p_width, int p_rows, const int* p_bits,
                                int p_bitsSkip, int p_shift, unsigned short p_color);
void __fastcall DrawGlyphAlpha8(unsigned char* p_dest, int p_destSkip, int p_width, int p_rows,
                                const unsigned char* p_alpha, int p_srcSkip, int p_srcLead, unsigned char p_color,
                                TBPalette* p_palette);
void __fastcall DrawGlyphAlpha16(unsigned short* p_dest, int p_destSkip, int p_width, int p_rows,
                                 const unsigned char* p_alpha, int p_srcSkip, int p_srcLead, unsigned int p_color);
void __fastcall UpdateBlendTable(TBPalette* p_palette, unsigned char p_invalidate);

inline signed char ReadChar(TBFile& p_file)
{
    signed char value;
    p_file.Read(&value, 1);
    return value;
}

inline unsigned char ReadByte(TBFile& p_file)
{
    unsigned char value;
    p_file.Read(&value, 1);
    return value;
}

inline unsigned short ReadWord(TBFile& p_file)
{
    unsigned short value;
    p_file.Read(&value, 2);
    return value;
}

inline unsigned int ReadDword(TBFile& p_file)
{
    unsigned int value;
    p_file.Read(&value, 4);
    return value;
}

inline void WriteWord(TBFile& p_file, unsigned short p_value)
{
    p_file.Write(&p_value, 2);
}

inline void WriteDword(TBFile& p_file, unsigned int p_value)
{
    p_file.Write(&p_value, 4);
}

// GLOBAL: RCRACERS 0x0046bae8
int g_blendMode = -1;

// GLOBAL: RCRACERS 0x0046baf0
MAT2 g_identityMatrix = {{0, 1}, {0, 0}, {0, 0}, {0, 1}};

// which palette entry a 15 bit colour is closest to
struct BlendEntry {
    BlendEntry() : m_known(0) {}

    unsigned char m_known;
    unsigned char m_index;
};

// GLOBAL: RCRACERS 0x010db62c
BlendEntry* g_blendTable; // pairs of valid flag and palette index for every 15 bit colour

// GLOBAL: RCRACERS 0x010db630
unsigned char g_blendTableComplete;

// SYNTHETIC: RCRACERS 0x004335a0
// $E6

// SYNTHETIC: RCRACERS 0x004335b0
// $E2

// SYNTHETIC: RCRACERS 0x004335c0
// $E5

// SYNTHETIC: RCRACERS 0x004335d0
// $E3

// GLOBAL: RCRACERS 0x010dae28
TBPalette TBFont::s_palette(0, 0);

// FUNCTION: RCRACERS 0x004335f0
TBFont::TBFont()
{
    memset(&m_bits, 0, sizeof(TBFont) - sizeof(TBResource));
}

// FUNCTION: RCRACERS 0x00433620
TBFont* __fastcall LoadFont(const char* p_name)
{
    TBBFile file;
    TBFont* font = dynamic_cast<TBFont*>(FindTBResource(p_name));
    if (font) {
        font->AddRef(1);
        return font;
    }

    if (file.Open(p_name, "rb") && file.FindChunk("TBF:", 0)) {
        int version = ReadWord(file);
        if (version <= 1002) {
            font = new TBFont;
            if (font) {
                if (version >= 1001) {
                    file.ReadString(font->m_name, 0x1f);
                }
                if (version >= 1002) {
                    font->m_flags = ReadDword(file);
                }

                for (int i = 0; i < 256; i++) {
                    if (version < 1002) {
                        font->m_glyphs[i].m_offset = ReadWord(file);
                        font->m_glyphs[i].m_left = ReadChar(file);
                        font->m_glyphs[i].m_top = ReadChar(file);
                        font->m_glyphs[i].m_width = ReadByte(file);
                        font->m_glyphs[i].m_height = ReadByte(file);
                        font->m_glyphs[i].m_advance = ReadByte(file);
                        font->m_glyphs[i].m_lineHeight = ReadByte(file);
                    }
                    else {
                        font->m_glyphs[i].m_offset = ReadDword(file);
                        font->m_glyphs[i].m_left = ReadWord(file);
                        font->m_glyphs[i].m_top = ReadWord(file);
                        font->m_glyphs[i].m_width = ReadWord(file);
                        font->m_glyphs[i].m_height = ReadWord(file);
                        font->m_glyphs[i].m_advance = ReadWord(file);
                        font->m_glyphs[i].m_lineHeight = ReadWord(file);
                    }
                }

                font->m_bitsSize = ReadDword(file);
                font->m_bits = (unsigned char*) AllocMemory(font->m_bitsSize, 0);
                if (!font->m_bits) {
                    delete font;
                    return 0;
                }
                file.Read(font->m_bits, font->m_bitsSize);
                if (font->m_flags & 1) {
                    font->MakeAlpha();
                }
                font->Register(p_name);
                return font;
            }
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00433940
TBFont* __fastcall CreateFontResource(HFONT p_font, int p_antialias)
{
    if (!p_font) {
        return 0;
    }

    LOGFONTA logFont;
    GetObjectA(p_font, sizeof(logFont), &logFont);
    char name[300];
    sprintf(name, "%s.%p", logFont.lfFaceName, p_font);

    TBFont* font = dynamic_cast<TBFont*>(FindTBResource(name));
    if (font) {
        font->AddRef(1);
        return font;
    }

    HDC dc = GetDC(0);
    SelectObject(dc, p_font);

    OUTLINETEXTMETRICA metrics;
    metrics.otmSize = sizeof(metrics);
    if (!GetOutlineTextMetricsA(dc, sizeof(metrics), &metrics)) {
        g_lastError = 2;
        ReleaseDC(0, dc);
        return 0;
    }

    font = new TBFont;
    if (!font) {
        ReleaseDC(0, dc);
        return 0;
    }

    CopyStringN(font->m_name, logFont.lfFaceName, 0x1f);
    int i = 0;
    unsigned int size = 0;
    int format = p_antialias ? GGO_GRAY8_BITMAP : GGO_BITMAP;
    GLYPHMETRICS glyphMetrics;
    FontGlyph* glyph = font->m_glyphs;
    for (; i < 256; i++, glyph++) {
        DWORD length = GetGlyphOutlineA(dc, i, format, &glyphMetrics, 0, 0, &g_identityMatrix);
        if (length == GDI_ERROR) {
            delete font;
            ReleaseDC(0, dc);
            g_lastError = 2;
            return 0;
        }
        glyph->m_offset = length;
        if (size & 3) {
            Trace("TBFont::Add()\nCharacter size is not a multiple of 4.");
        }
        size += length;
    }

    font->m_bitsSize = size;
    font->m_bits = (unsigned char*) AllocMemory(size, 0);
    if (!font->m_bits) {
        ReleaseDC(0, dc);
        delete font;
        return 0;
    }

    size = 0;
    unsigned char* bits = font->m_bits;
    glyph = font->m_glyphs;
    for (i = 0; i < 256; i++, glyph++) {
        DWORD length =
            GetGlyphOutlineA(dc, i, format, &glyphMetrics, glyph->m_offset, bits, &g_identityMatrix);
        glyph->m_offset = p_antialias ? size : size >> 2;
        glyph->m_left = (short) glyphMetrics.gmptGlyphOrigin.x;
        bits += length;
        glyph->m_top = (short) (metrics.otmTextMetrics.tmAscent - glyphMetrics.gmptGlyphOrigin.y);
        glyph->m_width = (unsigned short) ((glyphMetrics.gmBlackBoxX + 3) & 0xfffc);
        glyph->m_height = (unsigned short) glyphMetrics.gmBlackBoxY;
        glyph->m_advance = glyphMetrics.gmCellIncX;
        glyph->m_lineHeight = (unsigned short) metrics.otmTextMetrics.tmHeight;
        size += length;
    }

    if (p_antialias) {
        font->MakeAlpha();
    }
    else {
        // the rows of the bitmap as the drawing code reads them
        unsigned char* byte = font->m_bits;
        for (int at = 0; at < (int) size; at += 4, byte += 4) {
            *(unsigned int*) byte = (byte[0] << 24) | (byte[1] << 16) | (byte[2] << 8) | byte[3];
        }
    }

    ReleaseDC(0, dc);
    font->Register(name);
    return font;
}

// FUNCTION: RCRACERS 0x00433c60
bool TBFont::Release()
{
    if (!TBResource::Release()) {
        return false;
    }

    FreeMemory(m_bits);

    TBBuffer* buffer = (TBBuffer*) g_winBuffer;
    while (buffer) {
        if (buffer->m_unk0x4c == (int) this) {
            buffer->Unk0x004369b0(0);
        }
        buffer = buffer->m_next;
        if (buffer == (TBBuffer*) g_winBuffer) {
            break;
        }
    }

    delete this;
    return true;
}

// FUNCTION: RCRACERS 0x00433cc0
bool TBFont::Save(const char* p_name)
{
    TBBFile file;
    if (file.Open(p_name, "wb") && file.CreateChunk("TBF:")) {
        WriteWord(file, 1002);
        file.WriteString(m_name, 0);
        WriteDword(file, m_flags);

        for (int i = 0; i < 256; i++) {
            WriteDword(file, m_glyphs[i].m_offset);
            WriteWord(file, m_glyphs[i].m_left);
            WriteWord(file, m_glyphs[i].m_top);
            WriteWord(file, m_glyphs[i].m_width);
            WriteWord(file, m_glyphs[i].m_height);
            WriteWord(file, m_glyphs[i].m_advance);
            WriteWord(file, m_glyphs[i].m_lineHeight);
        }

        WriteDword(file, m_bitsSize);
        file.Write(m_bits, m_bitsSize);
        return true;
    }

    return false;
}

// FUNCTION: RCRACERS 0x00433e50
int TBFont::GetWidth(const char* p_text, int p_length, unsigned char p_kerning)
{
    if (p_text && *p_text && p_length) {
        int width = 0;
        int remaining = p_length - 1;
        while (p_text[1] && remaining) {
            width += m_glyphs[(unsigned char) *p_text].m_advance;
            p_text++;
            remaining--;
        }

        if (p_kerning && m_glyphs[(unsigned char) *p_text].m_width) {
            width += m_glyphs[(unsigned char) *p_text].m_width + m_glyphs[(unsigned char) *p_text].m_left;
        } else {
            width += m_glyphs[(unsigned char) *p_text].m_advance;
        }
        return width;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00433ee0
int TBFont::GetHeight(const char* p_text, int p_length)
{
    int height = 0;

    if (p_text) {
        while (p_length-- && *p_text) {
            if (m_glyphs[(unsigned char) *p_text].m_lineHeight > height) {
                height = m_glyphs[(unsigned char) *p_text].m_lineHeight;
            }
            p_text++;
        }
    }

    return height;
}

// FUNCTION: RCRACERS 0x00433f30
int TBFont::GetLineHeight()
{
    int height = 0;

    for (int i = 0; i < 256; i++) {
        if (m_glyphs[i].m_lineHeight > height) {
            height = m_glyphs[i].m_lineHeight;
        }
    }

    return height;
}

// FUNCTION: RCRACERS 0x00433f50
void TBFont::DrawString(TBBuffer* p_buffer, const char* p_text, int p_x, int p_y, int p_length)
{
    TBRect clip;

    if (!p_buffer) {
        p_buffer = (TBBuffer*) g_winBuffer;
    }
    p_buffer->GetClip(&clip);

    if (p_y < clip.m_y + clip.m_height && m_glyphs[0].m_lineHeight + p_y >= clip.m_y &&
        p_x < clip.m_x + clip.m_width) {
        const unsigned char* text = (const unsigned char*) p_text;
        while (p_length && *text) {
            if (m_glyphs[*text].m_width + p_x + m_glyphs[*text].m_left >= clip.m_x) {
                break;
            }
            p_x += m_glyphs[*text].m_advance;
            text++;
            p_length--;
        }

        if (*text) {
            if ((m_flags & 2) && p_buffer->m_palette) {
                UpdateBlendTable(p_buffer->m_palette, g_blendMode != 0);
            }
            p_buffer->Lock(0);

            while (p_length-- && *text) {
                FontGlyph* glyph = &m_glyphs[*text];
                int skipX = 0;
                int skipY = 0;
                int x = glyph->m_left + p_x;
                int width = glyph->m_width;
                int y = glyph->m_top + p_y;
                int rows = glyph->m_height;
                int columns = glyph->m_width;

                if (x >= clip.m_x + clip.m_width) {
                    break;
                }
                if (x + columns > clip.m_x + clip.m_width) {
                    columns = clip.m_width - x + clip.m_x;
                }
                if (x < clip.m_x) {
                    skipX = clip.m_x - x;
                    columns += x - clip.m_x;
                    x = clip.m_x;
                }
                if (y + rows > clip.m_y + clip.m_height) {
                    rows = clip.m_height - y + clip.m_y;
                }
                if (y < clip.m_y) {
                    skipY = clip.m_y - y;
                    rows += y - clip.m_y;
                    y = clip.m_y;
                }

                if (columns > 0 && rows > 0) {
                    int pitch = p_buffer->m_pitch;
                    int bytes = p_buffer->m_bytesPerPixel;
                    unsigned char* dest = p_buffer->m_bits + pitch * y + bytes * x;
                    int destSkip = pitch / bytes - columns;

                    if (m_flags & 2) {
                        const unsigned char* alpha = m_bits + glyph->m_offset + width * skipY;
                        int srcSkip = width - columns - skipX;
                        if (bytes == 1) {
                            DrawGlyphAlpha8(dest, destSkip, columns, rows, alpha, srcSkip, skipX,
                                            (unsigned char) p_buffer->m_color, p_buffer->m_palette);
                        }
                        else {
                            DrawGlyphAlpha16((unsigned short*) dest, destSkip, columns, rows, alpha, srcSkip, skipX,
                                             p_buffer->m_color);
                        }
                    }
                    else {
                        int shift = skipX & 0x1f;
                        const int* bits = (const int*) m_bits + (width + 0x1f) / 32 * skipY +
                                          ((unsigned int) skipX >> 5) + glyph->m_offset;
                        int bitsSkip = ((unsigned int) (width + 0x1f) >> 5) -
                                       ((unsigned int) (columns + shift + 0x1f) >> 5);
                        if (bytes == 1) {
                            DrawGlyphBits8(dest, destSkip, columns, rows, bits, bitsSkip, shift,
                                           (unsigned char) p_buffer->m_color);
                        }
                        else {
                            DrawGlyphBits16((unsigned short*) dest, destSkip, columns, rows, bits, bitsSkip, shift,
                                            (unsigned short) p_buffer->m_color);
                        }
                    }
                }

                p_x += glyph->m_advance;
                text++;
            }

            p_buffer->Unlock(0);
        }
    }
}

// FUNCTION: RCRACERS 0x004342d0
void __fastcall DrawGlyphBits8(unsigned char* p_dest, int p_destSkip, int p_width, int p_rows, const int* p_bits,
                               int p_bitsSkip, int p_shift, unsigned char p_color)
{
    while (p_rows--) {
        int bits = *p_bits++ << p_shift;
        int count = 0x20 - p_shift;
        int rest = p_width;
        if (count > rest) {
            count = rest;
        }

        if (rest > 0) {
            for (;;) {
                rest -= count;
                while (count-- && bits) {
                    if (bits < 0) {
                        *p_dest = p_color;
                    }
                    p_dest++;
                    bits <<= 1;
                }
                p_dest += count + 1;
                if (rest <= 0) {
                    break;
                }
                count = rest;
                if (count >= 0x20) {
                    count = 0x20;
                }
                bits = *p_bits++;
            }
        }

        p_dest += p_destSkip;
        p_bits += p_bitsSkip;
    }
}

// FUNCTION: RCRACERS 0x00434390
void __fastcall DrawGlyphBits16(unsigned short* p_dest, int p_destSkip, int p_width, int p_rows, const int* p_bits,
                                int p_bitsSkip, int p_shift, unsigned short p_color)
{
    while (p_rows--) {
        int bits = *p_bits++ << p_shift;
        int count = 0x20 - p_shift;
        int rest = p_width;
        if (count > rest) {
            count = rest;
        }

        if (rest > 0) {
            for (;;) {
                rest -= count;
                while (count-- && bits) {
                    if (bits < 0) {
                        *p_dest = p_color;
                    }
                    p_dest++;
                    bits <<= 1;
                }
                p_dest += count + 1;
                if (rest <= 0) {
                    break;
                }
                count = rest;
                if (count >= 0x20) {
                    count = 0x20;
                }
                bits = *p_bits++;
            }
        }

        p_bits += p_bitsSkip;
        p_dest += p_destSkip;
    }
}

inline void ScaleColor(PALETTEENTRY& p_mix, const unsigned char* p_color, unsigned char p_factor)
{
    p_mix.peBlue = (unsigned char) (p_color[2] * p_factor >> 8);
    p_mix.peGreen = (unsigned char) (p_color[1] * p_factor >> 8);
    p_mix.peRed = (unsigned char) (p_color[0] * p_factor >> 8);
}

inline void AddScaledColor(PALETTEENTRY& p_mix, const unsigned char* p_color, unsigned char p_factor)
{
    p_mix.peBlue += (unsigned char) (p_color[2] * p_factor >> 8);
    p_mix.peGreen += (unsigned char) (p_color[1] * p_factor >> 8);
    p_mix.peRed += (unsigned char) (p_color[0] * p_factor >> 8);
}

// FUNCTION: RCRACERS 0x00434450
void __fastcall DrawGlyphAlpha8(unsigned char* p_dest, int p_destSkip, int p_width, int p_rows,
                                const unsigned char* p_alpha, int p_srcSkip, int p_srcLead, unsigned char p_color,
                                TBPalette* p_palette)
{
    const unsigned char* color = p_palette->m_colors + p_color * 4;

    while (p_rows--) {
        p_alpha += p_srcLead;
        for (int x = p_width; x; x--) {
            unsigned char alpha = *p_alpha++;
            if (alpha == 0xff) {
                *p_dest = p_color;
            }
            else if (alpha) {
                PALETTEENTRY mix;
                int inverse = 0xff - alpha;
                ScaleColor(mix, p_palette->m_colors + *p_dest * 4, inverse);
                AddScaledColor(mix, color, alpha);

                BlendEntry* table = g_blendTable;
                if (table) {
                    int index = (((mix.peRed >> 3) << 10) | ((mix.peGreen >> 3) << 5) | (mix.peBlue >> 3)) & 0x7fff;
                    BlendEntry* entry = table + index;
                    if (!entry->m_known) {
                        entry->m_index = (unsigned char) ((TBPaletteSearch*) p_palette)->FindNearest(&mix, 10, 0xec);
                        entry->m_known = 1;
                    }
                    *p_dest = entry->m_index;
                }
                else {
                    *p_dest = (unsigned char) ((TBPaletteSearch*) p_palette)->FindNearest(&mix, 10, 0xec);
                }
            }
            p_dest++;
        }
        p_alpha += p_srcSkip;
        p_dest += p_destSkip;
    }
}

// blends in 15 bit colours
// FUNCTION: RCRACERS 0x00434620
void __fastcall DrawGlyphAlpha16(unsigned short* p_dest, int p_destSkip, int p_width, int p_rows,
                                 const unsigned char* p_alpha, int p_srcSkip, int p_srcLead, unsigned int p_color)
{
    while (p_rows--) {
        p_alpha += p_srcLead;
        for (int x = p_width; x; x--) {
            unsigned char alpha = *p_alpha++;
            if (alpha == 0xff) {
                *p_dest = (unsigned short) p_color;
            }
            else if (alpha) {
                unsigned int back = *p_dest;
                *p_dest = (unsigned short) (((((back & 0x3e0) * (0xff - alpha) + (p_color & 0x3e0) * alpha) >> 8) & 0x3e0)
                                            | ((((back & 0x1f) * (0xff - alpha) + (p_color & 0x1f) * alpha) >> 8) & 0x1f)
                                            | ((((back & 0x7c00) * (0xff - alpha) + (p_color & 0x7c00) * alpha) >> 8) & 0x7c00));
            }
            p_dest++;
        }
        p_alpha += p_srcSkip;
        p_dest += p_destSkip;
    }
}

// from the 65 gray levels of Windows to alpha values
// FUNCTION: RCRACERS 0x00434730
bool TBFont::MakeAlpha()
{
    if (m_flags & 2) {
        return true;
    }

    unsigned char* start = (unsigned char*) AllocMemory(m_bitsSize, 0);
    unsigned char* dest = start;
    for (int i = 0; i < 256; i++) {
        FontGlyph* glyph = &m_glyphs[i];
        unsigned char* source = m_bits + glyph->m_offset;
        glyph->m_offset = dest - start;
        for (int y = 0; y < glyph->m_height; y++) {
            for (int x = 0; x < glyph->m_width; x++) {
                unsigned short value = (unsigned short) (source[x] * 0xff);
                *dest++ = (unsigned char) (value / 0x41);
            }
            source += glyph->m_width;
        }
    }

    FreeMemory(m_bits);
    m_bits = start;
    m_flags = (m_flags & ~1) | 2;
    return true;
}

// FUNCTION: RCRACERS 0x00434820
void __fastcall UpdateBlendTable(TBPalette* p_palette, unsigned char p_invalidate)
{
    unsigned char equal[256];
    int i;

    if (g_blendMode == -1) {
        g_blendTable = new BlendEntry[0x8000];
        p_invalidate = 0;
    }
    g_blendMode = p_invalidate;

    if (g_blendTable) {
        if (p_palette && !((PaletteData*) p_palette)->IsEqual(&TBFont::s_palette)) {
            memset(equal, 0, sizeof(equal));
            for (i = 0; i < 256; i++) {
                unsigned char* color = &p_palette->m_colors[i * 4];
                unsigned char* shown = &TBFont::s_palette.m_colors[i * 4];
                equal[i] = color[0] == shown[0] && color[1] == shown[1] && color[2] == shown[2];
            }

            g_blendTableComplete = 0;
            BlendEntry* entry = g_blendTable;
            for (i = 0; i < 0x8000; i++, entry++) {
                if (entry->m_known) {
                    entry->m_known = equal[entry->m_index];
                }
            }
            ((PaletteColors*) &TBFont::s_palette)->CopyColors(p_palette);
        }

        if (g_blendMode && !g_blendTableComplete) {
            for (i = 0; i < 0x8000; i++) {
                if (!g_blendTable[i].m_known) {
                    PALETTEENTRY color;
                    color.peRed = (unsigned char) ((unsigned short) i >> 10) << 3;
                    color.peGreen = (unsigned char) ((unsigned int) i >> 5) << 3;
                    color.peBlue = (unsigned char) i << 3;
                    color.peFlags = 0;
                    g_blendTable[i].m_index =
                        (unsigned char) ((TBPaletteSearch*) &TBFont::s_palette)->FindNearest(&color, 10, 0xec);
                    g_blendTable[i].m_known = 1;
                }
            }
            g_blendTableComplete = g_blendMode != 0;
        }
    }
}
