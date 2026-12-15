// TBBuffer: an off-screen picture of the library with its clip rectangle, origin and draw modes. The buffers
// form a ring, g_winBuffer is the selected one. The pixel loops are in tables of routines, one per
// combination of the draw modes.
// NO-EH
#define TBBUFFER_VTABLE
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "chaos/graph/bmtable.h"
#include "chaos/graph/bufferpalette.h"
#include "chaos/graph/drawfuncs.h"
#include "chaos/graph/fill.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/misc/memory.h"
#include "shell/windowlib.h"

// the collected areas of a buffer that have to be copied to its window
struct DirtyList {
    DirtyList()
    {
        memset(this, 0, sizeof(*this));
        m_unk0x08 = 9;
    }
    ~DirtyList() { ((UpdateList*) this)->Clear(); }

    void Add(int p_x, int p_y, int p_width, int p_height, const TBRect* p_clip); // 0x43ef40
    void AddLine(const TBRect* p_line, const TBRect* p_clip);          // 0x43f2b0

    int m_unk0x00[2];
    int m_unk0x08;
    int m_unk0x0c[4];
};

void __cdecl Trace(const char* p_format, ...);            // 0x4033d0, empty
void __fastcall ForgetBuffer(TBBuffer* p_buffer); // 0x4390e0
int __fastcall ClipLineToEdges(Point* p_from, Point* p_to, const RECT* p_edges);
int __fastcall ClipParameter(int p_p, int p_q, int* p_enter, int* p_leave);

typedef void(__cdecl* BlitFunc)(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
typedef void(__cdecl* BlitPaletteFunc)(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                       int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                       int p_parity);
typedef void(__cdecl* RotateFunc)(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_stepX, int p_stepY, int p_destSkip, int p_parity);
typedef void(__cdecl* StretchFunc)(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                   int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                   int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                   int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags, int p_parity);
typedef void(__cdecl* StretchPaletteFunc)(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                          int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                          unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                          int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                          unsigned int p_palette, int p_parity);
typedef void(__cdecl* FillFunc)(unsigned char* p_dest, int p_skip, int p_width, int p_height, int p_color,
                                int p_parity);

extern TBBuffer g_defaultBuffer; // 0x10db640

// GLOBAL: RCRACERS 0x0046bb80
TBBuffer* g_noBuffer = &g_defaultBuffer;

// GLOBAL: RCRACERS 0x0046d04c
BlitFunc g_blit16[32] = {
    (BlitFunc) CopyRect16, (BlitFunc) CopyRectKeyed16,
    (BlitFunc) BlitRect16, (BlitFunc) BlitRectKeyed16,
    (BlitFunc) BlitRectBehind16, (BlitFunc) BlitRectBehind16,
    (BlitFunc) BlitRectBehind16Copy, (BlitFunc) BlitRectBehind16Copy,
    (BlitFunc) StippleRect16, (BlitFunc) StippleRectKeyed16,
    (BlitFunc) StippleRect16Copy, (BlitFunc) StippleRectKeyed16Copy,
    (BlitFunc) StippleRectBehind16, (BlitFunc) StippleRectBehind16,
    (BlitFunc) StippleRectBehind16Copy, (BlitFunc) StippleRectBehind16Copy,
    (BlitFunc) XorBlitKeyed16, (BlitFunc) XorBlitKeyed16,
    (BlitFunc) XorBlitKeyed16Copy, (BlitFunc) XorBlitKeyed16Copy,
    (BlitFunc) BlitRectBehind16, (BlitFunc) BlitRectBehind16,
    (BlitFunc) BlitRectBehind16Copy, (BlitFunc) BlitRectBehind16Copy,
    (BlitFunc) XorStippleRectKeyed16, (BlitFunc) XorStippleRectKeyed16,
    (BlitFunc) XorStippleRectKeyed16Copy, (BlitFunc) XorStippleRectKeyed16Copy,
    (BlitFunc) StippleRectBehind16, (BlitFunc) StippleRectBehind16,
    (BlitFunc) StippleRectBehind16Copy, (BlitFunc) StippleRectBehind16Copy,
};

// GLOBAL: RCRACERS 0x0046d0cc
StretchFunc g_stretch16[32] = {
    (StretchFunc) StretchRect16, (StretchFunc) StretchRectKeyed16,
    0, 0,
    (StretchFunc) StretchRectBehind16, (StretchFunc) StretchRectBehind16,
    0, 0,
    (StretchFunc) StretchStippleRect16, (StretchFunc) StretchStippleRectKeyed16,
    0, 0,
    (StretchFunc) StretchStippleRectBehind16, (StretchFunc) StretchStippleRectBehind16,
    0, 0,
    (StretchFunc) StretchXorRectKeyed16, (StretchFunc) StretchXorRectKeyed16,
    0, 0,
    (StretchFunc) StretchRectBehind16, (StretchFunc) StretchRectBehind16,
    0, 0,
    (StretchFunc) StretchXorStippleRectKeyed16, (StretchFunc) StretchXorStippleRectKeyed16,
    0, 0,
    (StretchFunc) StretchStippleRectBehind16, (StretchFunc) StretchStippleRectBehind16,
    0, 0,
};

// GLOBAL: RCRACERS 0x0046d164
BlitPaletteFunc g_blit8To16[32] = {
    (BlitPaletteFunc) CopyPaletteRect16, (BlitPaletteFunc) CopyPaletteRectKeyed16,
    (BlitPaletteFunc) CopyPaletteRectTranslated16, (BlitPaletteFunc) CopyPaletteRectTranslatedKeyed16,
    (BlitPaletteFunc) CopyPaletteRectBehind16, (BlitPaletteFunc) CopyPaletteRectBehind16,
    (BlitPaletteFunc) Blit8To16EmptyTranslated, (BlitPaletteFunc) Blit8To16EmptyTranslated,
    (BlitPaletteFunc) Blit8To16Stipple, (BlitPaletteFunc) Blit8To16StippleKeyed,
    (BlitPaletteFunc) Blit8To16StippleTranslated, (BlitPaletteFunc) Blit8To16StippleKeyedTranslated,
    (BlitPaletteFunc) Blit8To16StippleEmpty, (BlitPaletteFunc) Blit8To16StippleEmpty,
    (BlitPaletteFunc) Blit8To16StippleEmptyTranslated, (BlitPaletteFunc) Blit8To16StippleEmptyTranslated,
    (BlitPaletteFunc) Blit8To16Xor, (BlitPaletteFunc) Blit8To16Xor,
    (BlitPaletteFunc) Blit8To16XorTranslated, (BlitPaletteFunc) Blit8To16XorTranslated,
    (BlitPaletteFunc) CopyPaletteRectBehind16, (BlitPaletteFunc) CopyPaletteRectBehind16,
    (BlitPaletteFunc) Blit8To16EmptyTranslated, (BlitPaletteFunc) Blit8To16EmptyTranslated,
    (BlitPaletteFunc) Blit8To16XorStipple, (BlitPaletteFunc) Blit8To16XorStipple,
    (BlitPaletteFunc) Blit8To16XorStippleTranslated, (BlitPaletteFunc) Blit8To16XorStippleTranslated,
    (BlitPaletteFunc) Blit8To16StippleEmpty, (BlitPaletteFunc) Blit8To16StippleEmpty,
    (BlitPaletteFunc) Blit8To16StippleEmptyTranslated, (BlitPaletteFunc) Blit8To16StippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x0046d1e4
BlitPaletteFunc g_blit8To16Mirrored[32] = {
    (BlitPaletteFunc) MirrorPaletteRect16, (BlitPaletteFunc) MirrorPaletteRectKeyed16,
    (BlitPaletteFunc) Blit8To16MirroredTranslated, (BlitPaletteFunc) Blit8To16MirroredKeyedTranslated,
    (BlitPaletteFunc) Blit8To16MirroredEmpty, (BlitPaletteFunc) Blit8To16MirroredEmpty,
    (BlitPaletteFunc) Blit8To16MirroredEmptyTranslated, (BlitPaletteFunc) Blit8To16MirroredEmptyTranslated,
    (BlitPaletteFunc) Blit8To16MirroredStipple, (BlitPaletteFunc) Blit8To16MirroredStippleKeyed,
    (BlitPaletteFunc) Blit8To16MirroredStippleTranslated, (BlitPaletteFunc) Blit8To16MirroredStippleKeyedTranslated,
    (BlitPaletteFunc) Blit8To16MirroredStippleEmpty, (BlitPaletteFunc) Blit8To16MirroredStippleEmpty,
    (BlitPaletteFunc) Blit8To16MirroredStippleEmptyTranslated, (BlitPaletteFunc) Blit8To16MirroredStippleEmptyTranslated,
    (BlitPaletteFunc) Blit8To16MirroredXor, (BlitPaletteFunc) Blit8To16MirroredXor,
    (BlitPaletteFunc) Blit8To16MirroredXorTranslated, (BlitPaletteFunc) Blit8To16MirroredXorTranslated,
    (BlitPaletteFunc) Blit8To16MirroredEmpty, (BlitPaletteFunc) Blit8To16MirroredEmpty,
    (BlitPaletteFunc) Blit8To16MirroredEmptyTranslated, (BlitPaletteFunc) Blit8To16MirroredEmptyTranslated,
    (BlitPaletteFunc) Blit8To16MirroredXorStipple, (BlitPaletteFunc) Blit8To16MirroredXorStipple,
    (BlitPaletteFunc) Blit8To16MirroredXorStippleTranslated, (BlitPaletteFunc) Blit8To16MirroredXorStippleTranslated,
    (BlitPaletteFunc) Blit8To16MirroredStippleEmpty, (BlitPaletteFunc) Blit8To16MirroredStippleEmpty,
    (BlitPaletteFunc) Blit8To16MirroredStippleEmptyTranslated, (BlitPaletteFunc) Blit8To16MirroredStippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x0046d264
StretchPaletteFunc g_stretch8To16[32] = {
    (StretchPaletteFunc) Stretch8To16, (StretchPaletteFunc) Stretch8To16Keyed,
    (StretchPaletteFunc) Stretch8To16Translated, (StretchPaletteFunc) Stretch8To16KeyedTranslated,
    (StretchPaletteFunc) Stretch8To16Empty, (StretchPaletteFunc) Stretch8To16Empty,
    (StretchPaletteFunc) Stretch8To16EmptyTranslated, (StretchPaletteFunc) Stretch8To16EmptyTranslated,
    (StretchPaletteFunc) Stretch8To16Stipple, (StretchPaletteFunc) Stretch8To16StippleKeyed,
    (StretchPaletteFunc) Stretch8To16StippleTranslated, (StretchPaletteFunc) Stretch8To16StippleKeyedTranslated,
    (StretchPaletteFunc) Stretch8To16StippleEmpty, (StretchPaletteFunc) Stretch8To16StippleEmpty,
    (StretchPaletteFunc) Stretch8To16StippleEmptyTranslated, (StretchPaletteFunc) Stretch8To16StippleEmptyTranslated,
    (StretchPaletteFunc) Stretch8To16Xor, (StretchPaletteFunc) Stretch8To16Xor,
    (StretchPaletteFunc) Stretch8To16XorTranslated, (StretchPaletteFunc) Stretch8To16XorTranslated,
    (StretchPaletteFunc) Stretch8To16Empty, (StretchPaletteFunc) Stretch8To16Empty,
    (StretchPaletteFunc) Stretch8To16EmptyTranslated, (StretchPaletteFunc) Stretch8To16EmptyTranslated,
    (StretchPaletteFunc) Stretch8To16XorStipple, (StretchPaletteFunc) Stretch8To16XorStipple,
    (StretchPaletteFunc) Stretch8To16XorStippleTranslated, (StretchPaletteFunc) Stretch8To16XorStippleTranslated,
    (StretchPaletteFunc) Stretch8To16StippleEmpty, (StretchPaletteFunc) Stretch8To16StippleEmpty,
    (StretchPaletteFunc) Stretch8To16StippleEmptyTranslated, (StretchPaletteFunc) Stretch8To16StippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x0046d2e4
StretchPaletteFunc g_stretch8To16Mirrored[32] = {
    (StretchPaletteFunc) Stretch8To16Mirrored, (StretchPaletteFunc) Stretch8To16MirroredKeyed,
    (StretchPaletteFunc) Stretch8To16MirroredTranslated, (StretchPaletteFunc) Stretch8To16MirroredKeyedTranslated,
    (StretchPaletteFunc) Stretch8To16MirroredEmpty, (StretchPaletteFunc) Stretch8To16MirroredEmpty,
    (StretchPaletteFunc) Stretch8To16MirroredEmptyTranslated, (StretchPaletteFunc) Stretch8To16MirroredEmptyTranslated,
    (StretchPaletteFunc) Stretch8To16MirroredStipple, (StretchPaletteFunc) Stretch8To16MirroredStippleKeyed,
    (StretchPaletteFunc) Stretch8To16MirroredStippleTranslated, (StretchPaletteFunc) Stretch8To16MirroredStippleKeyedTranslated,
    (StretchPaletteFunc) Stretch8To16MirroredStippleEmpty, (StretchPaletteFunc) Stretch8To16MirroredStippleEmpty,
    (StretchPaletteFunc) Stretch8To16MirroredStippleEmptyTranslated, (StretchPaletteFunc) Stretch8To16MirroredStippleEmptyTranslated,
    (StretchPaletteFunc) Stretch8To16MirroredXor, (StretchPaletteFunc) Stretch8To16MirroredXor,
    (StretchPaletteFunc) Stretch8To16MirroredXorTranslated, (StretchPaletteFunc) Stretch8To16MirroredXorTranslated,
    (StretchPaletteFunc) Stretch8To16MirroredEmpty, (StretchPaletteFunc) Stretch8To16MirroredEmpty,
    (StretchPaletteFunc) Stretch8To16MirroredEmptyTranslated, (StretchPaletteFunc) Stretch8To16MirroredEmptyTranslated,
    (StretchPaletteFunc) Stretch8To16MirroredXorStipple, (StretchPaletteFunc) Stretch8To16MirroredXorStipple,
    (StretchPaletteFunc) Stretch8To16MirroredXorStippleTranslated, (StretchPaletteFunc) Stretch8To16MirroredXorStippleTranslated,
    (StretchPaletteFunc) Stretch8To16MirroredStippleEmpty, (StretchPaletteFunc) Stretch8To16MirroredStippleEmpty,
    (StretchPaletteFunc) Stretch8To16MirroredStippleEmptyTranslated, (StretchPaletteFunc) Stretch8To16MirroredStippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x0046d47c
BlitFunc g_blit8[32] = {
    (BlitFunc) Blit8, (BlitFunc) Blit8Keyed,
    (BlitFunc) Blit8Translated, (BlitFunc) Blit8KeyedTranslated,
    (BlitFunc) Blit8Empty, (BlitFunc) Blit8Empty,
    (BlitFunc) Blit8EmptyTranslated, (BlitFunc) Blit8EmptyTranslated,
    (BlitFunc) Blit8Stipple, (BlitFunc) Blit8StippleKeyed,
    (BlitFunc) Blit8StippleTranslated, (BlitFunc) Blit8StippleKeyedTranslated,
    (BlitFunc) Blit8StippleEmpty, (BlitFunc) Blit8StippleEmpty,
    (BlitFunc) Blit8StippleEmptyTranslated, (BlitFunc) Blit8StippleEmptyTranslated,
    (BlitFunc) Blit8Xor, (BlitFunc) Blit8Xor,
    (BlitFunc) Blit8XorTranslated, (BlitFunc) Blit8XorTranslated,
    (BlitFunc) Blit8Empty, (BlitFunc) Blit8Empty,
    (BlitFunc) Blit8EmptyTranslated, (BlitFunc) Blit8EmptyTranslated,
    (BlitFunc) Blit8XorStipple, (BlitFunc) Blit8XorStipple,
    (BlitFunc) Blit8XorStippleTranslated, (BlitFunc) Blit8XorStippleTranslated,
    (BlitFunc) Blit8StippleEmpty, (BlitFunc) Blit8StippleEmpty,
    (BlitFunc) Blit8StippleEmptyTranslated, (BlitFunc) Blit8StippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x0046d4fc
StretchFunc g_stretch8[32] = {
    (StretchFunc) Stretch8, (StretchFunc) Stretch8Keyed,
    (StretchFunc) Stretch8Translated, (StretchFunc) Stretch8KeyedTranslated,
    (StretchFunc) Stretch8Empty, (StretchFunc) Stretch8Empty,
    (StretchFunc) Stretch8EmptyTranslated, (StretchFunc) Stretch8EmptyTranslated,
    (StretchFunc) Stretch8Stipple, (StretchFunc) Stretch8StippleKeyed,
    (StretchFunc) Stretch8StippleTranslated, (StretchFunc) Stretch8StippleKeyedTranslated,
    (StretchFunc) Stretch8StippleEmpty, (StretchFunc) Stretch8StippleEmpty,
    (StretchFunc) Stretch8StippleEmptyTranslated, (StretchFunc) Stretch8StippleEmptyTranslated,
    (StretchFunc) Stretch8Xor, (StretchFunc) Stretch8Xor,
    (StretchFunc) Stretch8XorTranslated, (StretchFunc) Stretch8XorTranslated,
    (StretchFunc) Stretch8Empty, (StretchFunc) Stretch8Empty,
    (StretchFunc) Stretch8EmptyTranslated, (StretchFunc) Stretch8EmptyTranslated,
    (StretchFunc) Stretch8XorStipple, (StretchFunc) Stretch8XorStipple,
    (StretchFunc) Stretch8XorStippleTranslated, (StretchFunc) Stretch8XorStippleTranslated,
    (StretchFunc) Stretch8StippleEmpty, (StretchFunc) Stretch8StippleEmpty,
    (StretchFunc) Stretch8StippleEmptyTranslated, (StretchFunc) Stretch8StippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x0046d59c
RotateFunc g_rotate8[32] = {
    (RotateFunc) Rotate8, (RotateFunc) Rotate8Keyed,
    (RotateFunc) Rotate8Translated, (RotateFunc) Rotate8KeyedTranslated,
    (RotateFunc) Rotate8Empty, (RotateFunc) Rotate8Empty,
    (RotateFunc) Rotate8EmptyTranslated, (RotateFunc) Rotate8EmptyTranslated,
    (RotateFunc) Rotate8Stipple, (RotateFunc) Rotate8StippleKeyed,
    (RotateFunc) Rotate8StippleTranslated, (RotateFunc) Rotate8StippleKeyedTranslated,
    (RotateFunc) Rotate8StippleEmpty, (RotateFunc) Rotate8StippleEmpty,
    (RotateFunc) Rotate8StippleEmptyTranslated, (RotateFunc) Rotate8StippleEmptyTranslated,
    (RotateFunc) Rotate8Xor, (RotateFunc) Rotate8Xor,
    (RotateFunc) Rotate8XorTranslated, (RotateFunc) Rotate8XorTranslated,
    (RotateFunc) Rotate8Empty, (RotateFunc) Rotate8Empty,
    (RotateFunc) Rotate8EmptyTranslated, (RotateFunc) Rotate8EmptyTranslated,
    (RotateFunc) Rotate8XorStipple, (RotateFunc) Rotate8XorStipple,
    (RotateFunc) Rotate8XorStippleTranslated, (RotateFunc) Rotate8XorStippleTranslated,
    (RotateFunc) Rotate8StippleEmpty, (RotateFunc) Rotate8StippleEmpty,
    (RotateFunc) Rotate8StippleEmptyTranslated, (RotateFunc) Rotate8StippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x0046d61c
StretchFunc g_rotateStretch8[32] = {
    (StretchFunc) RotateStretch8, (StretchFunc) RotateStretch8Keyed,
    (StretchFunc) RotateStretch8Translated, (StretchFunc) RotateStretch8KeyedTranslated,
    (StretchFunc) RotateStretch8Empty, (StretchFunc) RotateStretch8Empty,
    (StretchFunc) RotateStretch8EmptyTranslated, (StretchFunc) RotateStretch8EmptyTranslated,
    (StretchFunc) RotateStretch8Stipple, (StretchFunc) RotateStretch8StippleKeyed,
    (StretchFunc) RotateStretch8StippleTranslated, (StretchFunc) RotateStretch8StippleKeyedTranslated,
    (StretchFunc) RotateStretch8StippleEmpty, (StretchFunc) RotateStretch8StippleEmpty,
    (StretchFunc) RotateStretch8StippleEmptyTranslated, (StretchFunc) RotateStretch8StippleEmptyTranslated,
    (StretchFunc) RotateStretch8Xor, (StretchFunc) RotateStretch8Xor,
    (StretchFunc) RotateStretch8XorTranslated, (StretchFunc) RotateStretch8XorTranslated,
    (StretchFunc) RotateStretch8Empty, (StretchFunc) RotateStretch8Empty,
    (StretchFunc) RotateStretch8EmptyTranslated, (StretchFunc) RotateStretch8EmptyTranslated,
    (StretchFunc) RotateStretch8XorStipple, (StretchFunc) RotateStretch8XorStipple,
    (StretchFunc) RotateStretch8XorStippleTranslated, (StretchFunc) RotateStretch8XorStippleTranslated,
    (StretchFunc) RotateStretch8StippleEmpty, (StretchFunc) RotateStretch8StippleEmpty,
    (StretchFunc) RotateStretch8StippleEmptyTranslated, (StretchFunc) RotateStretch8StippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x0046d69c
FillFunc g_fill16[32] = {
    (FillFunc) FillRect16, (FillFunc) FillRect16,
    (FillFunc) FillRect16, (FillFunc) FillRect16,
    (FillFunc) FillRectEmpty16, (FillFunc) FillRectEmpty16,
    (FillFunc) FillRectEmpty16, (FillFunc) FillRectEmpty16,
    (FillFunc) FillStipple16, (FillFunc) FillStipple16,
    (FillFunc) FillStipple16, (FillFunc) FillStipple16,
    (FillFunc) FillStippleEmpty16, (FillFunc) FillStippleEmpty16,
    (FillFunc) FillStippleEmpty16, (FillFunc) FillStippleEmpty16,
    (FillFunc) XorRect16, (FillFunc) XorRect16,
    (FillFunc) XorRect16, (FillFunc) XorRect16,
    (FillFunc) XorRectEmpty16, (FillFunc) XorRectEmpty16,
    (FillFunc) XorRectEmpty16, (FillFunc) XorRectEmpty16,
    (FillFunc) XorStipple16, (FillFunc) XorStipple16,
    (FillFunc) XorStipple16, (FillFunc) XorStipple16,
    (FillFunc) XorStippleEmpty16, (FillFunc) XorStippleEmpty16,
    (FillFunc) XorStippleEmpty16, (FillFunc) XorStippleEmpty16,
};

// GLOBAL: RCRACERS 0x0046d71c
FillFunc g_fill8[32] = {
    (FillFunc) FillRect8, (FillFunc) FillRect8,
    (FillFunc) FillRect8Translated, (FillFunc) FillRect8Translated,
    (FillFunc) FillRect8Empty, (FillFunc) FillRect8Empty,
    (FillFunc) FillRect8EmptyTranslated, (FillFunc) FillRect8EmptyTranslated,
    (FillFunc) FillStipple8, (FillFunc) FillStipple8,
    (FillFunc) FillStipple8Translated, (FillFunc) FillStipple8Translated,
    (FillFunc) FillStipple8Empty, (FillFunc) FillStipple8Empty,
    (FillFunc) FillStipple8EmptyTranslated, (FillFunc) FillStipple8EmptyTranslated,
    (FillFunc) XorRect, (FillFunc) XorRect,
    (FillFunc) XorRectTranslated, (FillFunc) XorRectTranslated,
    (FillFunc) XorRectEmpty, (FillFunc) XorRectEmpty,
    (FillFunc) XorRectEmptyTranslated, (FillFunc) XorRectEmptyTranslated,
    (FillFunc) XorStipple, (FillFunc) XorStipple,
    (FillFunc) XorStippleTranslated, (FillFunc) XorStippleTranslated,
    (FillFunc) XorStippleEmpty, (FillFunc) XorStippleEmpty,
    (FillFunc) XorStippleEmptyTranslated, (FillFunc) XorStippleEmptyTranslated,
};

// GLOBAL: RCRACERS 0x010dbe98
int g_lineTop;

// GLOBAL: RCRACERS 0x010dbe9c
int g_lineRows;

// GLOBAL: RCRACERS 0x010dbea0
int g_unk0x010dbea0;

// GLOBAL: RCRACERS 0x010dbea4
int g_unk0x010dbea4;

// GLOBAL: RCRACERS 0x010dbeac
Span* g_firstLineSpan;

// GLOBAL: RCRACERS 0x010dbeb0
Span* g_lineSpans;

// GLOBAL: RCRACERS 0x010dbeb8
TableImage g_bufferImage;

// GLOBAL: RCRACERS 0x010dbecc
int g_bufferWidth;

// GLOBAL: RCRACERS 0x010dbed0
int g_bufferHeight;

// GLOBAL: RCRACERS 0x010dbed4
int g_bufferColor;

// GLOBAL: RCRACERS 0x010dbed8
unsigned int g_bufferMode;

// the index into the routine tables
#define BLIT_INDEX(index)      \
    unsigned int mode = m_mode; \
    int index = 0;             \
    if (mode & 1) {            \
        index = 1;             \
    }                          \
    if (mode & 0x100) {        \
        index |= 2;            \
    }                          \
    if (mode & 0x80) {         \
        index |= 4;            \
    }                          \
    if (mode & 4) {            \
        index |= 8;            \
    }                          \
    if (mode & 0x200) {        \
        index |= 0x10;         \
    }

// SYNTHETIC: RCRACERS 0x00434b70
// TBBuffer::`scalar deleting destructor'

// FUNCTION: RCRACERS 0x00434b90
TBBuffer::~TBBuffer()
{
    if (this != g_noBuffer) {
        ForgetBuffer(this);
        TBBuffer* previous = this;
        while (previous->m_next != this) {
            previous = previous->m_next;
        }
        previous->m_next = m_next;
        if (this == (TBBuffer*) g_winBuffer) {
            g_noBuffer->Select();
        }
        FreeMemory(m_bits);
        if (m_palette) {
            delete m_palette;
        }
        delete m_updates;
    }
}

// FUNCTION: RCRACERS 0x00434c10
void TBBuffer::AllocateImage()
{
    if (!m_bits && m_width && m_height && m_pitch) {
        m_bits = (unsigned char*) AllocMemory(m_pitch * m_height, 0);
        if (!m_bits) {
            Trace("TBBuffer::AllocateImage : Unable to allocate image for buffer!\nWidth = %d,  Height = %d,  "
                  "Stride = %d",
                  m_width, m_height, m_pitch);
        }
        if (m_bytesPerPixel == 1) {
            m_palette = (TBPaletteSearch*) new TBPalette(0, 0);
        }
    }
}

// FUNCTION: RCRACERS 0x00434c90
TBBuffer* TBBuffer::Select()
{
    TBBuffer* previous = (TBBuffer*) g_winBuffer;
    g_winBuffer = (WinBuffer*) this;
    g_bufferWidth = m_width;
    g_bufferHeight = m_height;
    g_bufferColor = m_color;
    g_bufferMode = m_mode;
    return previous;
}

// FUNCTION: RCRACERS 0x00434cc0
void TBBuffer::Blit(const TBRect* p_source, TBBuffer* p_target, const TBRect* p_dest)
{
    TBRect rect;
    TBRect clip;
    if (p_source && p_target && p_dest && p_dest->m_width > 0 && p_dest->m_height > 0 && p_source->m_width > 0
        && p_source->m_height > 0) {
        TableImage* image = GetImage();
        if (image) {
            rect = *p_dest;
            if (rect.m_x < 0) {
                rect.m_width += rect.m_x;
                rect.m_x = 0;
            }
            if (rect.m_width + rect.m_x > p_target->m_width) {
                rect.m_width = p_target->m_width - rect.m_x;
            }
            if (rect.m_y < 0) {
                rect.m_height += rect.m_y;
                rect.m_y = 0;
            }
            if (rect.m_height + rect.m_y > p_target->m_height) {
                rect.m_height = p_target->m_height - rect.m_y;
            }
            if (rect.m_width > 0 && rect.m_height > 0) {
                unsigned int mode = p_target->ClearMode(0xfef);
                p_target->GetClip(&clip);
                p_target->SetClip(&rect);
                Lock(0);
                image->m_bits = m_bits;
                if (p_dest->m_width == p_source->m_width && p_dest->m_height == p_source->m_height) {
                    p_target->DrawImage(image, p_dest->m_x - p_source->m_x, p_dest->m_y - p_source->m_y, 0);
                } else {
                    p_target->StretchImage(image,
                                           p_dest->m_x - p_source->m_x * p_dest->m_width / p_source->m_width,
                                           p_dest->m_y - p_source->m_y * p_dest->m_height / p_source->m_height,
                                           image->m_width * p_dest->m_width / p_source->m_width,
                                           image->m_height * p_dest->m_height / p_source->m_height, 0);
                }
                Unlock(0);
                p_target->SetClip(&clip);
                p_target->SetMode(mode);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00434ec0
void TBBuffer::Show(const TBRect* p_rect)
{
    TBRect rect = *p_rect;
    TBRect dest;
    TBBuffer* target = m_target;
    if (target && m_bits) {
        if (rect.m_x < 0) {
            rect.m_width += rect.m_x;
            rect.m_x = 0;
        }
        if (rect.m_width + rect.m_x > m_width) {
            rect.m_width = m_width - rect.m_x;
        }
        if (rect.m_y < 0) {
            rect.m_height += rect.m_y;
            rect.m_y = 0;
        }
        if (rect.m_y + rect.m_height > m_height) {
            rect.m_height = m_height - rect.m_y;
        }
        if (rect.m_width > 0 && rect.m_height > 0) {
            if (!(m_mode & 0x40)) {
                dest = rect;
            } else {
                dest.m_x = target->m_width * rect.m_x / m_width;
                dest.m_y = target->m_height * rect.m_y / m_height;
                dest.m_width = target->m_width * rect.m_width / m_width;
                dest.m_height = target->m_height * rect.m_height / m_height;
            }
            dest.m_x -= m_originX;
            dest.m_y -= m_originY;
            Lock(1);
            Blit(&rect, target, &dest);
            Unlock(1);
        }
    }
}

// FUNCTION: RCRACERS 0x00435000
TableImage* TBBuffer::GetImage()
{
    g_bufferImage.m_width = (short) m_width;
    g_bufferImage.m_height = (short) m_height;
    g_bufferImage.m_bytesPerPixel = (short) m_bytesPerPixel;
    g_bufferImage.m_pitch = (short) m_pitch;
    g_bufferImage.m_bits = m_bits;
    if (m_palette) {
        g_bufferImage.m_palette = m_palette->m_handle;
    } else {
        g_bufferImage.m_palette = 0;
    }
    return &g_bufferImage;
}

// what BLIT_INDEX does, as a function: DrawImage only matches with the mode taken by reference
inline int BlitIndex(const unsigned int& p_mode)
{
    int index = 0;
    if (p_mode & 1) {
        index = 1;
    }
    if (p_mode & 0x100) {
        index |= 2;
    }
    if (p_mode & 0x80) {
        index |= 4;
    }
    if (p_mode & 4) {
        index |= 8;
    }
    if (p_mode & 0x200) {
        index |= 0x10;
    }
    return index;
}

// FUNCTION: RCRACERS 0x00435060
void TBBuffer::DrawImage(const TableImage* p_image, int p_x, int p_y, int p_flags)
{
    if (p_image && p_image->m_bits && this != g_noBuffer) {
        if (p_flags & 8) {
            p_flags ^= 0xb;
        }
        if (p_flags & 0xc) {
            DrawImageRotated(p_image, p_x, p_y, p_flags);
            return;
        }
        RECT edges;
        GetClipEdges(&edges);
        int height = p_image->m_height;
        int width = p_image->m_width;
        if (width + p_x <= edges.left || height + p_y <= edges.top || p_x >= edges.right || p_y >= edges.bottom) {
            return;
        }
        int skipBottom = 0;
        int skipRight = 0;
        int skipTop = 0;
        int skipLeft = 0;
        if (p_x < edges.left) {
            skipLeft = edges.left - p_x;
            p_x += skipLeft;
            width -= skipLeft;
        }
        if (width + p_x > edges.right) {
            skipRight = width - edges.right + p_x;
            width -= skipRight;
        }
        if (p_y < edges.top) {
            skipTop = edges.top - p_y;
            p_y += skipTop;
            height -= skipTop;
        }
        if (height + p_y > edges.bottom) {
            skipBottom = height - edges.bottom + p_y;
            height -= skipBottom;
        }
        if (width > 0 && height > 0) {
            Lock(0);
            unsigned char* dest = m_bits + m_bytesPerPixel * p_x + m_pitch * p_y;
            int destSkip = m_pitch - m_bytesPerPixel * width;
            int sourceSkip;
            switch (p_flags & 3) {
            case 0:
                sourceSkip = p_image->m_pitch - p_image->m_bytesPerPixel * width;
                break;
            case 1:
                sourceSkip = p_image->m_bytesPerPixel * width + p_image->m_pitch;
                skipLeft = skipRight + width - 1;
                break;
            case 2:
                sourceSkip = -(p_image->m_bytesPerPixel * width + p_image->m_pitch);
                skipTop = skipBottom + height - 1;
                break;
            case 3:
                sourceSkip = p_image->m_bytesPerPixel * width - p_image->m_pitch;
                skipLeft = skipRight + width - 1;
                skipTop = skipBottom + height - 1;
                break;
            }
            const short& depth = p_image->m_bytesPerPixel;
            const unsigned char* source = p_image->m_bits + p_image->m_pitch * skipTop + depth * skipLeft;
            int index = BlitIndex(m_mode);
            if (depth == 1 && m_bytesPerPixel == 1) {
                BlitFunc blit = g_blit8[index];
                if (blit && dest) {
                    blit(dest, source, width, height, sourceSkip, destSkip, p_flags & 1, (p_x + p_y) & 1);
                }
            } else if (depth == 1 && m_bytesPerPixel == 2) {
                if (!p_image->m_palette) {
                    Trace("TBBuffer::Draw(Bitmap) : Drawing to 16 bit buffer with a 8 bit bitmap that has no remap "
                          "table.");
                } else {
                    BlitPaletteFunc blit = (p_flags & 1) ? g_blit8To16Mirrored[index] : g_blit8To16[index];
                    if (blit && dest) {
                        blit(dest, source, width, height, sourceSkip, destSkip, p_image->m_palette,
                             (p_x + p_y) & 1);
                    }
                }
            } else if (depth == 2 && m_bytesPerPixel == 2) {
                BlitFunc blit = g_blit16[index];
                if (blit && dest) {
                    blit(dest, source, width, height, sourceSkip, destSkip, p_flags & 1, (p_x + p_y) & 1);
                }
            }
            Unlock(0);
            if (m_updates && (m_mode & 0x10)) {
                m_updates->Add(p_x, p_y, width, height, &m_clip);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00435450
void TBBuffer::DrawImageRotated(const TableImage* p_image, int p_x, int p_y, int p_flags)
{
    if (p_image && p_image->m_bits && this != g_noBuffer) {
        if (!(p_flags & 0xc)) {
            p_flags |= 4;
        }
        RECT edges;
        GetClipEdges(&edges);
        int width = p_image->m_height;
        int height = p_image->m_width;
        if (width + p_x <= edges.left || height + p_y <= edges.top || p_x >= edges.right || p_y >= edges.bottom) {
            return;
        }
        int skipTop = 0;
        int skipLeft = 0;
        if (p_x < edges.left) {
            skipLeft = edges.left - p_x;
            p_x += skipLeft;
            width -= skipLeft;
        }
        if (width + p_x > edges.right) {
            width = edges.right - p_x;
        }
        if (p_y < edges.top) {
            skipTop = edges.top - p_y;
            p_y += skipTop;
            height -= skipTop;
        }
        if (height + p_y > edges.bottom) {
            height = edges.bottom - p_y;
        }
        if (width > 0 && height > 0) {
            Lock(0);
            unsigned char* dest = m_bits + m_pitch * p_y + m_bytesPerPixel * p_x;
            int destSkip = m_pitch - m_bytesPerPixel * width;
            int column;
            int row;
            int stepX;
            int stepY;
            switch (p_flags & 3) {
            case 0:
                stepX = -p_image->m_pitch;
                stepY = (p_image->m_pitch * width + 1) * p_image->m_bytesPerPixel;
                column = skipTop;
                row = p_image->m_height - skipLeft - 1;
                break;
            case 1:
                stepX = -p_image->m_pitch;
                stepY = (p_image->m_pitch * width - 1) * p_image->m_bytesPerPixel;
                column = p_image->m_width - skipTop - 1;
                row = p_image->m_height - skipLeft - 1;
                break;
            case 2:
                stepX = p_image->m_pitch;
                stepY = (1 - p_image->m_pitch * width) * p_image->m_bytesPerPixel;
                row = skipLeft;
                column = skipTop;
                break;
            case 3:
                stepX = p_image->m_pitch;
                stepY = (-1 - p_image->m_pitch * width) * p_image->m_bytesPerPixel;
                column = p_image->m_width - skipTop - 1;
                row = skipLeft;
                break;
            }
            short depth = p_image->m_bytesPerPixel;
            const unsigned char* source = p_image->m_bits + p_image->m_pitch * row + depth * column;
            BLIT_INDEX(index)
            if (depth == 1 && m_bytesPerPixel == 1) {
                RotateFunc blit = g_rotate8[index];
                if (blit && dest) {
                    blit(dest, source, width, height, stepX, stepY, destSkip, (p_x + p_y) & 1);
                }
            }
            Unlock(0);
            if (m_updates && (m_mode & 0x10)) {
                m_updates->Add(p_x, p_y, width, height, &m_clip);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00435740
void TBBuffer::StretchImage(const TableImage* p_image, int p_x, int p_y, int p_width, int p_height, int p_flags)
{
    int drawn = 0;
    if (p_image && p_image->m_bits && this != g_noBuffer && p_width > 0 && p_height > 0) {
        if (p_flags & 8) {
            p_flags ^= 0xb;
        }
        if (p_flags & 0xc) {
            StretchImageRotated(p_image, p_x, p_y, p_width, p_height, p_flags);
            return;
        }
        RECT edges;
        GetClipEdges(&edges);
        int sourceY = 0;
        int sourceX = 0;
        int sourceWidth = p_image->m_width;
        int sourceHeight = p_image->m_height;
        int destHeight = p_height;
        int fullWidth = sourceWidth;
        int fullHeight = sourceHeight;
        int destWidth = p_width;
        int skipTop = 0;
        int skipLeft = 0;
        if (p_x < edges.left) {
            skipLeft = edges.left - p_x;
            p_x += skipLeft;
            p_width -= skipLeft;
            sourceX = skipLeft * sourceWidth / destWidth;
        }
        if (p_x + p_width > edges.right) {
            int cut = p_x - edges.right + p_width;
            p_width -= cut;
            sourceWidth -= cut * sourceWidth / destWidth;
        }
        if (p_y < edges.top) {
            skipTop = edges.top - p_y;
            p_y += skipTop;
            p_height -= skipTop;
            sourceY = skipTop * sourceHeight / destHeight;
        }
        if (p_height + p_y > edges.bottom) {
            int cut = p_y - edges.bottom + p_height;
            p_height -= cut;
            sourceHeight -= cut * sourceHeight / destHeight;
        }
        if (p_width > 0 && p_height > 0 && sourceWidth > 0 && sourceHeight > 0) {
            int x = p_x;
            Lock(0);
            int destSkip;
            int sourcePitch;
            switch (p_flags & 3) {
            case 0:
                destSkip = m_pitch - m_bytesPerPixel * p_width;
                sourcePitch = p_image->m_pitch;
                break;
            case 1:
                destSkip = m_bytesPerPixel * p_width + m_pitch;
                x += p_width - 1;
                sourceX = fullWidth - sourceWidth;
                sourcePitch = p_image->m_pitch;
                break;
            case 2:
                destSkip = m_pitch - m_bytesPerPixel * p_width;
                sourceY = fullHeight - sourceY - 1;
                sourcePitch = -p_image->m_pitch;
                break;
            case 3:
                destSkip = m_bytesPerPixel * p_width + m_pitch;
                x += p_width - 1;
                sourceX = fullWidth - sourceWidth;
                sourcePitch = -p_image->m_pitch;
                sourceY = fullHeight - sourceY - 1;
                break;
            }
            short depth = p_image->m_bytesPerPixel;
            const unsigned char* source = p_image->m_bits + p_image->m_pitch * sourceY + depth * sourceX;
            unsigned char* dest = m_bits + m_pitch * p_y + m_bytesPerPixel * x;
            BLIT_INDEX(index)
            if (depth == 1 && m_bytesPerPixel == 1) {
                StretchFunc blit = g_stretch8[index];
                if (blit) {
                    blit(source, sourcePitch, sourceWidth, sourceHeight, fullWidth, fullHeight, dest, destSkip,
                         p_width, p_height, destWidth, destHeight, skipLeft, skipTop, p_flags & 1, (x + p_y) & 1);
                    drawn = 1;
                }
            } else if (depth == 1 && m_bytesPerPixel == 2) {
                if (!p_image->m_palette) {
                    Trace("TBBuffer::Draw(Bitmap) : Drawing to 16 bit buffer with a 8 bit bitmap that has no remap "
                          "table.");
                } else {
                    StretchPaletteFunc blit = (p_flags & 1) ? g_stretch8To16Mirrored[index] : g_stretch8To16[index];
                    if (blit) {
                        blit(source, sourcePitch, sourceWidth, sourceHeight, fullWidth, fullHeight, dest, destSkip,
                             p_width, p_height, destWidth, destHeight, skipLeft, skipTop, p_image->m_palette,
                             (x + p_y) & 1);
                        drawn = 1;
                    }
                }
            } else if (depth == 2 && m_bytesPerPixel == 2) {
                StretchFunc blit = g_stretch16[index];
                if (blit) {
                    blit(source, sourcePitch, sourceWidth, sourceHeight, fullWidth, fullHeight, dest, destSkip,
                         p_width, p_height, destWidth, destHeight, skipLeft, skipTop, p_flags & 1, (x + p_y) & 1);
                    drawn = 1;
                }
            }
            Unlock(0);
            if (drawn && m_updates && (m_mode & 0x10)) {
                m_updates->Add(p_x, p_y, p_width, p_height, &m_clip);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00435c40
void TBBuffer::StretchImageRotated(const TableImage* p_image, int p_x, int p_y, int p_width, int p_height,
                                   int p_flags)
{
    int drawn = 0;
    if (p_image && p_image->m_bits && this != g_noBuffer && p_width > 0 && p_height > 0) {
        unsigned int turn = (~(unsigned int) p_flags >> 1 & 1) | ((p_flags & 1) << 1) | (p_flags & 0xc);
        RECT edges;
        GetClipEdges(&edges);
        int sourceX = 0;
        int sourceY = 0;
        int sourceWidth = p_image->m_width;
        int fullWidth = sourceWidth;
        int sourceHeight = p_image->m_height;
        int fullHeight = sourceHeight;
        int destWidth = p_width;
        int destHeight = p_height;
        int skipLeft = 0;
        int skipTop = 0;
        // on the screen the picture is p_height wide and p_width high
        if (p_x < edges.left) {
            skipLeft = edges.left - p_x;
            p_x += skipLeft;
            p_height -= skipLeft;
            sourceY = skipLeft * sourceHeight / destHeight;
            sourceHeight -= sourceY;
        }
        if (p_x + p_height > edges.right) {
            int cut = p_x - edges.right + p_height;
            p_height -= cut;
            sourceHeight -= cut * fullHeight / destHeight;
        }
        if (p_y < edges.top) {
            skipTop = edges.top - p_y;
            p_y += skipTop;
            p_width -= skipTop;
            sourceX = skipTop * sourceWidth / destWidth;
            sourceWidth -= sourceX;
        }
        if (p_y + p_width > edges.bottom) {
            int cut = p_y - edges.bottom + p_width;
            p_width -= cut;
            sourceWidth -= cut * fullWidth / destWidth;
        }
        if (p_width > 0 && p_height > 0 && sourceWidth > 0 && sourceHeight > 0) {
            int top = p_y;
            int left = p_x;
            Lock(0);
            int destSkip;
            int sourcePitch;
            switch (turn & 3) {
            case 0:
                destSkip = m_pitch - m_bytesPerPixel * p_height;
                sourcePitch = p_image->m_pitch;
                break;
            case 1:
                destSkip = m_bytesPerPixel * p_height + m_pitch;
                p_x += p_height - 1;
                sourcePitch = p_image->m_pitch;
                sourceY = fullHeight - sourceHeight - sourceY;
                break;
            case 2:
                destSkip = -(m_bytesPerPixel * p_height + m_pitch);
                p_y += p_width - 1;
                sourcePitch = p_image->m_pitch;
                sourceX = fullWidth - sourceWidth - sourceX;
                break;
            case 3:
                destSkip = m_bytesPerPixel * p_height - m_pitch;
                p_x += p_height - 1;
                p_y += p_width - 1;
                sourcePitch = p_image->m_pitch;
                sourceX = fullWidth - sourceWidth - sourceX;
                sourceY = fullHeight - sourceHeight - sourceY;
                break;
            }
            short depth = p_image->m_bytesPerPixel;
            const unsigned char* source = p_image->m_bits + p_image->m_pitch * sourceY + depth * sourceX;
            unsigned char* dest = m_bits + m_pitch * p_y + m_bytesPerPixel * p_x;
            // BLIT_INDEX written out: this function only matches with the index declared first
            int index = 0;
            unsigned int mode = m_mode;
            if (mode & 1) {
                index = 1;
            }
            if (mode & 0x100) {
                index |= 2;
            }
            if (mode & 0x80) {
                index |= 4;
            }
            if (mode & 4) {
                index |= 8;
            }
            if (mode & 0x200) {
                index |= 0x10;
            }
            if (depth == 1 && m_bytesPerPixel == 1) {
                StretchFunc blit = g_rotateStretch8[index];
                if (blit) {
                    blit(source, sourcePitch, sourceWidth, sourceHeight, fullWidth, fullHeight, dest, destSkip,
                         p_width, p_height, destWidth, destHeight, skipTop, skipLeft, turn & 1, (p_x + p_y) & 1);
                    drawn = 1;
                }
            }
            Unlock(0);
            if (drawn && m_updates && (m_mode & 0x10)) {
                m_updates->Add(left, top, p_height, p_width, &m_clip);
            }
        }
    }
}

void TBBuffer::Lock(int p_select)
{
}

void TBBuffer::Unlock(int p_select)
{
}

// FUNCTION: RCRACERS 0x00436050
void TBBuffer::UpdatePalette(int p_flags)
{
}

void TBBuffer::Unk0x20()
{
}

// FUNCTION: RCRACERS 0x00436060
void TBBuffer::SetPalette(TBPalette* p_palette)
{
    if (m_palette) {
        ((PaletteColors*) m_palette)->CopyColors(p_palette);
    }
}

// FUNCTION: RCRACERS 0x00436080
HDC TBBuffer::GetMemoryDC()
{
    return 0;
}

HWND TBBuffer::GetWindow()
{
    return 0;
}

// FUNCTION: RCRACERS 0x00436090
void TBBuffer::Paint(HWND p_window, HDC p_dc)
{
}

// FUNCTION: RCRACERS 0x004360a0
void TBBuffer::DrawRect(TBRect* p_rect)
{
    int drawn = 0;
    int x = p_rect->m_x;
    int y = p_rect->m_y;
    int width = p_rect->m_width;
    int height = p_rect->m_height;
    RECT edges;
    if (width > 0 && height > 0 && this != g_noBuffer) {
        if (!(m_mode & 8)) {
            int right = x + width - 1;
            DrawLine(&TBRect(x, y, right, y));
            DrawLine(&TBRect(right, y, right, height + y - 1));
            int bottom = height + y - 1;
            DrawLine(&TBRect(x, bottom, right, bottom));
            DrawLine(&TBRect(x, y, x, bottom));
        } else {
            GetClipEdges(&edges);
            if (x < edges.left) {
                width += x - edges.left;
                x = edges.left;
            }
            if (y < edges.top) {
                height += y - edges.top;
                y = edges.top;
            }
            if (x + width > edges.right) {
                width = edges.right - x;
            }
            if (height + y > edges.bottom) {
                height = edges.bottom - y;
            }
            if (width > 0 && height > 0) {
                if (width == 1 || height == 1) {
                    DrawLine(&TBRect(x, y, x + width - 1, height + y - 1));
                } else {
                    Lock(0);
                    BLIT_INDEX(index)
                    unsigned char* dest = m_bits + x * m_bytesPerPixel + y * m_pitch;
                    int depth = m_bytesPerPixel;
                    int pitch = m_pitch;
                    FillFunc fill = 0;
                    if (depth == 1) {
                        fill = g_fill8[index];
                    } else if (depth == 2) {
                        fill = g_fill16[index];
                    }
                    if (fill && m_bits) {
                        fill(dest, pitch - depth * width, width, height, m_color, (x + y) & 1);
                        drawn = 1;
                    }
                    Unlock(0);
                    if (drawn && m_updates && (m_mode & 0x10)) {
                        m_updates->Add(x, y, width, height, &m_clip);
                    }
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00436330
void TBBuffer::DrawLine(const TBRect* p_line)
{
    if (this != g_noBuffer) {
        RECT edges;
        GetClipEdges(&edges);
        edges.right--;
        edges.bottom--;
        Point from;
        Point to;
        from.x = p_line->m_x;
        from.y = p_line->m_y;
        to.x = p_line->m_width;
        to.y = p_line->m_height;
        if (ClipLineToEdges(&from, &to, &edges)) {
            BuildLineSpans(g_lineSpans, &from, &to);
            g_lineTop = from.y;
            if (from.y >= to.y) {
                g_lineTop = to.y;
            }
            g_lineRows = (from.y - to.y < 0 ? to.y - from.y : from.y - to.y) + 1;
            g_firstLineSpan = g_lineSpans;
            g_unk0x010dbea4 = g_unk0x010dbea0 - g_lineRows - 1;
            Lock(0);
            if (m_bytesPerPixel == 1) {
                FillSpans8(m_bits, m_pitch, g_firstLineSpan, g_lineTop, m_color);
            } else if (m_bytesPerPixel == 2) {
                FillSpans16((unsigned short*) m_bits, m_pitch, g_firstLineSpan, g_lineTop, m_color);
            }
            Unlock(0);
            if (m_updates && (m_mode & 0x10)) {
                m_updates->AddLine(p_line, &m_clip);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00436480
void TBBuffer::GetClip(TBRect* p_rect)
{
    if (p_rect) {
        *p_rect = m_clip;
    }
}

// FUNCTION: RCRACERS 0x004364b0
void TBBuffer::GetClipEdges(RECT* p_edges)
{
    if (p_edges) {
        p_edges->left = m_clip.m_x;
        p_edges->right = m_clip.m_width + m_clip.m_x;
        p_edges->top = m_clip.m_y;
        p_edges->bottom = m_clip.m_height + m_clip.m_y;
    }
}

// FUNCTION: RCRACERS 0x004364e0
void TBBuffer::SetClipEdges(RECT* p_edges)
{
    int changed = 0;
    if (p_edges) {
        RECT old = *p_edges;
        if (p_edges->left < 0) {
            p_edges->left = 0;
            changed = 1;
        }
        if (p_edges->right < p_edges->left) {
            Trace("SetClipRect, right < left. \nright = %d \nleft = %d", old.right, old.left);
            return;
        }
        if (p_edges->right - p_edges->left > m_width) {
            p_edges->right = p_edges->left - m_width;
            changed = 1;
        }
        if (p_edges->top < 0) {
            p_edges->top = 0;
            changed = 1;
        }
        if (p_edges->bottom < p_edges->top) {
            Trace("SetClipRect, bottom < top. \nbottom = %d \ntop = %d", old.bottom, old.top);
            return;
        }
        if (p_edges->bottom - p_edges->top > m_height) {
            p_edges->bottom = m_height;
            changed = 1;
        }
        if (changed) {
            Trace("SetClipRect, pRect bigger than buffer size. \ntop = %d \nleft = %d \nright = %d \nbottom = %d",
                  old.left, old.top, old.right, old.bottom);
        }
        m_clip.m_x = p_edges->left;
        m_clip.m_width = p_edges->right - p_edges->left;
        m_clip.m_y = p_edges->top;
        m_clip.m_height = p_edges->bottom - p_edges->top;
    }
}

// FUNCTION: RCRACERS 0x004365f0
void TBBuffer::SetClip(const TBRect* p_rect)
{
    int changed = 0;
    TBRect* rect = (TBRect*) p_rect;
    if (rect) {
        RECT old = *(const RECT*) rect;
        if (rect->m_x < 0) {
            int x = rect->m_x;
            rect->m_x = 0;
            rect->m_width += x;
            changed = 1;
        }
        if (rect->m_x > m_width) {
            Trace("SetClipRect, x > Buffer width. \nw = %d", rect->m_x);
            return;
        }
        if (rect->m_width + rect->m_x > m_width) {
            rect->m_width = m_width - rect->m_x;
            changed = 1;
        }
        if (rect->m_width < 0) {
            Trace("SetClipRect, width < 0. \nx = %d, w = %d", old.left, old.right);
            return;
        }
        if (0 > rect->m_y) {
            rect->m_height += rect->m_y;
            rect->m_y = 0;
            changed = 1;
        }
        if (rect->m_y > m_height) {
            Trace("SetClipRect, y > Buffer height. \nh = %d", rect->m_y);
            return;
        } else {
            if (rect->m_height + rect->m_y > m_height) {
                rect->m_height = m_height - rect->m_y;
                changed = 1;
            }
            if (rect->m_height < 0) {
                Trace("SetClipRect, height < 0. \ny = %d, h = %d", old.top, old.bottom);
                return;
            }
            if (changed != 0) {
                Trace("SetClipRect, rect bigger than buffer size. \nx = %d \ny = %d \nw = %d\n h = %d", old.left, old.top, old.right, old.bottom);
            }
            m_clip.m_x = rect->m_x;
            m_clip.m_width = rect->m_width;
            m_clip.m_y = rect->m_y;
            m_clip.m_height = rect->m_height;
        }
    }
}

// FUNCTION: RCRACERS 0x00436750
void TBBuffer::SetClip(int p_x, int p_y, int p_width, int p_height)
{
    int changed = 0;
    if (p_x < 0) {
        p_width += p_x;
        p_x = 0;
        changed = 1;
    }
    if (p_width + p_x > m_width) {
        p_width = m_width - p_x;
        changed = 1;
    }
    if (p_width < 0) {
        Trace("SetClipRect, net width < 0. \nw = %d", p_width);
        return;
    }
    if (p_y < 0) {
        p_height += p_y;
        p_y = 0;
        changed = 1;
    }
    if (p_y + p_height > m_height) {
        p_height = m_height - p_y;
        changed = 1;
    }
    if (p_height < 0) {
        Trace("SetClipRect, net height < 0. \nh = %d", p_height);
        return;
    }
    if (changed) {
        Trace("SetClipRect, rect bigger than buffer size. x = %d \ny = %d \nw = %d\n h = %d", p_x, p_y, p_width,
              p_height);
    }
    m_clip.m_height = p_height;
    m_clip.m_y = p_y;
    m_clip.m_x = p_x;
    m_clip.m_width = p_width;
}

// FUNCTION: RCRACERS 0x00436820
int TBBuffer::SetColor(int p_color)
{
    if (this == g_noBuffer) {
        return 0;
    }
    if (m_bytesPerPixel == 2 && !(p_color & 0x10000)) {
        // the colours shown at the moment
        PALETTEENTRY* shown = (PALETTEENTRY*) BufferPalette::s_palette.m_colors;
        p_color = 0x10000 | ((shown[p_color].peRed & 0xfffffff8) << 7) | ((shown[p_color].peGreen & 0xfffffff8) << 2)
                  | (shown[p_color].peBlue >> 3);
    } else if (m_bytesPerPixel == 1 && (p_color & 0x10000) && m_palette) {
        PALETTEENTRY color;
        color.peRed = (BYTE) ((unsigned short) p_color >> 10) << 3;
        color.peGreen = (BYTE) ((unsigned int) p_color >> 5) << 3;
        color.peBlue = (BYTE) p_color << 3;
        color.peFlags = 0;
        p_color = m_palette->FindNearest(&color, 0, 0x100);
    }
    int previous = m_color;
    m_color = p_color;
    if (this == (TBBuffer*) g_winBuffer) {
        g_bufferColor = p_color;
    }
    return previous;
}

// FUNCTION: RCRACERS 0x004368e0
unsigned int TBBuffer::SetMode(int p_mode)
{
    if (m_mode & 0xfffff000) {
        return m_mode;
    }
    if (this == g_noBuffer) {
        return 0;
    }
    unsigned int previous = m_mode & p_mode;
    m_mode |= p_mode;
    if (!m_updates && (m_mode & 0x10)) {
        m_updates = new DirtyList;
    }
    if (this == (TBBuffer*) g_winBuffer) {
        g_bufferMode = m_mode;
    }
    return previous;
}

// FUNCTION: RCRACERS 0x00436960
unsigned int TBBuffer::ClearMode(int p_mode)
{
    if (p_mode & 0xfffff000) {
        return m_mode;
    }
    if (this == g_noBuffer) {
        return 0;
    }
    unsigned int previous = m_mode & p_mode;
    m_mode = ~p_mode & m_mode;
    if (this == (TBBuffer*) g_winBuffer) {
        g_bufferMode = m_mode;
    }
    return previous;
}

// FUNCTION: RCRACERS 0x004369b0
int TBBuffer::Unk0x004369b0(int p_unk)
{
    if (this == g_noBuffer) {
        return 0;
    }
    int previous = m_unk0x4c;
    m_unk0x4c = p_unk;
    return previous;
}

// FUNCTION: RCRACERS 0x004369d0
void TBBuffer::SetOrigin(int p_x, int p_y)
{
    if (this != g_noBuffer) {
        m_originX = p_x;
        m_originY = p_y;
    }
}

// FUNCTION: RCRACERS 0x004369f0
void TBBuffer::SetBackColor(int p_color)
{
    if (this != g_noBuffer) {
        unsigned int mode = SetMode(8);
        int previous = SetColor(p_color);
        DrawRect(&TBRect(0, 0, m_width, m_height));
        SetColor(previous);
        if (!mode) {
            ClearMode(8);
        }
    }
}

// FUNCTION: RCRACERS 0x00436a60
void WinBuffer::Show(int p_x, int p_y, int p_width, int p_height, unsigned char p_stretch)
{
    TBBuffer* buffer = (TBBuffer*) this;
    if (!buffer->m_updates) {
        buffer->m_updates = new DirtyList;
    }
    if (buffer->m_updates) {
        buffer->m_updates->Add(p_x, p_y, p_width, p_height, p_stretch ? &buffer->m_clip : 0);
    }
}

// FUNCTION: RCRACERS 0x00436ad0
void TBBuffer::AddClip(const TBRect* p_rect, unsigned char p_useClip)
{
    if (!m_updates) {
        m_updates = new DirtyList;
    }
    if (m_updates) {
        m_updates->Add(p_rect->m_x, p_rect->m_y, p_rect->m_width, p_rect->m_height,
                       p_useClip ? &m_clip : 0);
    }
}

// cuts the line down to the part inside p_edges, 0 if nothing is left
// FUNCTION: RCRACERS 0x00436b40
int __fastcall ClipLineToEdges(Point* p_from, Point* p_to, const RECT* p_edges)
{
    int result = 0;
    int left = p_edges->left;
    int right = p_edges->right;
    int top = p_edges->top;
    int bottom = p_edges->bottom;
    int toY = p_to->y;
    int fromX = p_from->x;
    int fromY = p_from->y;
    int toX = p_to->x;
    int enter = 0;
    int leave = 0x10000;
    int dx = toX - fromX;
    int roundX = dx < 0 ? -0x8000 : 0x8000;
    if (ClipParameter(-dx, fromX - left, &enter, &leave)
        && ClipParameter(dx, right - fromX, &enter, &leave)) {
        int dy = toY - fromY;
        int roundY = dy < 0 ? -0x8000 : 0x8000;
        if (ClipParameter(-dy, fromY - top, &enter, &leave)
            && ClipParameter(dy, bottom - fromY, &enter, &leave)) {
            if (leave < 0x10000) {
                toX = (dx * leave + roundX) / 0x10000 + fromX;
                toY = (dy * leave + roundY) / 0x10000 + fromY;
            }
            if (enter > 0) {
                fromX += (dx * enter + roundX) / 0x10000;
                fromY += (dy * enter + roundY) / 0x10000;
            }
            result = 1;
        }
    }
    p_from->x = fromX;
    p_from->y = fromY;
    p_to->y = toY;
    p_to->x = toX;
    return result;
}

// one edge of Liang-Barsky in 16.16
// FUNCTION: RCRACERS 0x00436d10
int __fastcall ClipParameter(int p_p, int p_q, int* p_enter, int* p_leave)
{
    int result = 1;
    if (p_p < 0) {
        int t = (p_q << 16) / p_p;
        if (t > *p_leave) {
            result = 0;
        } else if (t > *p_enter) {
            *p_enter = t;
        }
    } else if (p_p > 0) {
        int t = (p_q << 16) / p_p;
        if (t < *p_enter) {
            result = 0;
        } else if (t < *p_leave) {
            *p_leave = t;
        }
    } else if (p_q < 0) {
        result = 0;
    }
    return result;
}
