#ifndef FILL_H
#define FILL_H

#include "chaos/graph/surface.h"

// One row of a filled shape. The rows are a list, a row may start on the same line as the one before. SIZE 0x40
struct Span {
    unsigned int m_flags; // 0x00, 0x20 = one line further down, 4 = skip
    int m_unk0x04[2];
    int m_x; // 0x0c
    int m_unk0x10[10];
    int m_length;  // 0x38, pixels - 1
    Span* m_next; // 0x3c
};

// The routines below are hand written assembly in the original.

// XOR p_color into a rectangle, p_skip leads from the end of a row to the start of the next one
void __cdecl XorRect(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color);
void __cdecl XorRectTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color);
// only the pixels that are 0
void __cdecl XorRectEmpty(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color);
void __cdecl XorRectEmptyTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height,
                                    unsigned char p_color);
// every second pixel as on a chess board, p_phase selects which half
void __cdecl XorStipple(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color,
                        unsigned char p_phase);
void __cdecl XorStippleTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height,
                                  unsigned char p_color, unsigned char p_phase);
void __cdecl XorStippleEmpty(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color,
                             unsigned char p_phase);
void __cdecl XorStippleEmptyTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height,
                                       unsigned char p_color, unsigned char p_phase);

void __cdecl FillSpans8(unsigned char* p_pixels, int p_pitch, const Span* p_span, int p_y, int p_color);
void __cdecl FillSpans16(unsigned short* p_pixels, int p_pitch, const Span* p_span, int p_y, unsigned short p_color);

// the spans of a line, p_spans needs one entry for each line between the two points
void __cdecl BuildLineSpans(Span* p_spans, const Point* p_from, const Point* p_to);

#endif
