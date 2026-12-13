// The static objects of the buffers and the constructor of TBBuffer. Names invented.
// NO-EH

#define TBPALETTE_DESTRUCTOR
#define TBBUFFER_CONSTRUCTOR

#include <windows.h>
#include <string.h>

#include "chaos/graph/bufferpalette.h"
#include "chaos/graph/fill.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/misc/memory.h"

struct WinBuffer;
extern WinBuffer* g_winBuffer; // 0x10dbec8

extern int g_lineTop;          // 0x10dbe98
extern int g_lineRows;         // 0x10dbe9c
extern int g_unk0x010dbea0;    // 0x10dbea0
extern int g_unk0x010dbea4;    // 0x10dbea4
extern int g_unk0x010dbea8;    // 0x10dbea8
extern Span* g_firstLineSpan;  // 0x10dbeac
extern Span* g_lineSpans;      // 0x10dbeb0

// memory of the line drawing, set up before the program starts
struct LineSpanSetup {
    LineSpanSetup()
    {
        g_lineSpans = (Span*) AllocMemory(0x20000, 1);
        g_lineRows = 0;
        g_lineTop = 0;
        g_unk0x010dbea0 = 0x800;
        g_unk0x010dbea4 = 0x800;
        g_unk0x010dbea8 = 0;
        g_firstLineSpan = g_lineSpans;
    }
};

// SYNTHETIC: RCRACERS 0x004349d0
// $E6

// SYNTHETIC: RCRACERS 0x004349e0
// $E2

// SYNTHETIC: RCRACERS 0x004349f0
// $E5

// SYNTHETIC: RCRACERS 0x00434a00
// $E3

// GLOBAL: RCRACERS 0x010db638
// $S4

// GLOBAL: RCRACERS 0x010db690
TBPalette BufferPalette::s_palette(0, 0);

// SYNTHETIC: RCRACERS 0x00434a20
// $E9

// SYNTHETIC: RCRACERS 0x00434a30
// $E8

LineSpanSetup g_lineSpanSetup;

// SYNTHETIC: RCRACERS 0x00434a70
// $E14

// SYNTHETIC: RCRACERS 0x00434a80
// $E11

// SYNTHETIC: RCRACERS 0x00434aa0
// $E13

// SYNTHETIC: RCRACERS 0x00434ab0
// $E12

// GLOBAL: RCRACERS 0x010db640
TBBuffer g_defaultBuffer(1, 1, 1, 1);

// FUNCTION: RCRACERS 0x00434ac0
TBBuffer::TBBuffer(int p_width, int p_height, int p_bitsPerPixel, int p_allocate)
{
    memset(&m_type, 0, 0x4c);
    m_width = p_width;
    m_height = p_height;
    m_bytesPerPixel = p_bitsPerPixel / 8;
    m_pitch = (m_bytesPerPixel * p_width + 3) & ~3;
    m_clip.m_x = 0;
    m_clip.m_y = 0;
    m_clip.m_width = p_width;
    m_clip.m_height = p_height;
    m_mode = 1;
    m_type = 1;

    if (!g_winBuffer) {
        g_winBuffer = (WinBuffer*) this;
    }
    m_next = ((TBBuffer*) g_winBuffer)->m_next;
    ((TBBuffer*) g_winBuffer)->m_next = this;

    if (p_allocate) {
        AllocateImage();
    }
}
