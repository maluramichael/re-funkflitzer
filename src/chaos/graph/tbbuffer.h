#ifndef TBBUFFER_H
#define TBBUFFER_H

#include <windows.h>

#include "chaos/graph/palette.h"
#include "chaos/gui/button.h"

// TBPalette of chaos/graph/palette.h, one more declaration there changes the code of Track::OnLoading
struct TBPaletteSearch : public TBPalette {
    // the entry closest to p_color among p_count entries from p_first on
    int FindNearest(const tagPALETTEENTRY* p_color, int p_first, int p_count); // 0x439c20
};

class TBTextControl;
struct TableImage;
struct DirtyList;

// drawing surface of the library, name from the RTTI, not rebuilt yet; novtable: its vtable stays in the original
// chaos/graph/bufferinit.cpp and tbbuffer.cpp need the table, everywhere else it is left out
// VTABLE: RCRACERS 0x0046362c
#if defined(TBBUFFER_CONSTRUCTOR) || defined(TBBUFFER_VTABLE)
class TBBuffer {
#else
class __declspec(novtable) TBBuffer {
#endif
public:
    virtual ~TBBuffer();                           // vtable+0x00
    virtual void Show(const TBRect* p_rect);       // vtable+0x04
    virtual void Lock(int p_select);               // vtable+0x08
    virtual void Unlock(int p_select);             // vtable+0x0c
    virtual void UpdatePalette(int p_flags);       // vtable+0x10
    virtual void SetPalette(TBPalette* p_palette); // vtable+0x14
    virtual void DrawRect(TBRect* p_rect);         // vtable+0x18
    virtual HDC GetMemoryDC();                     // vtable+0x1c
    virtual void Unk0x20();                        // vtable+0x20
    virtual HWND GetWindow();                      // vtable+0x24
    virtual void Paint(HWND p_window, HDC p_dc);   // vtable+0x28
    virtual void Blit(const TBRect* p_source, TBBuffer* p_target, const TBRect* p_dest); // vtable+0x2c

    TBBuffer(int p_width, int p_height, int p_bitsPerPixel, int p_unk); // 0x434ac0

    void SetOrigin(int p_x, int p_y);                                      // 0x4369d0
    void DrawImage(const TableImage* p_image, int p_x, int p_y, int p_flags); // 0x435060

    // returns the colour that was set before
    int SetColor(int p_color); // 0x436820
    // both return the flags that were set before
    unsigned int SetMode(int p_mode);   // 0x4368e0
    unsigned int ClearMode(int p_mode); // 0x436960
    TBBuffer* Select();                 // 0x434c90, returns the previous one

    void SetClip(const TBRect* p_rect);            // 0x4365f0
    void GetClip(TBRect* p_rect);                  // 0x436480
    void AddClip(const TBRect* p_rect, unsigned char p_useClip); // 0x436ad0
    void DrawLine(const TBRect* p_line);           // 0x436330, from x/y to width/height
    void SetBackColor(int p_color);                // 0x4369f0

    void DrawControl(TBTextControl* p_control);

    int Unk0x004369b0(int p_unk); // 0x4369b0, sets the font, returns the previous one
    void AllocateImage();         // 0x434c10

    int m_type;                 // 0x04, 2 = window
    TBBuffer* m_next;           // 0x08, all of them, a ring
    unsigned char* m_bits;      // 0x0c
    TBPaletteSearch* m_palette; // 0x10, 0 with 16 bit colours
    TBBuffer* m_target;         // 0x14, Show copies to it
    DirtyList* m_updates;       // 0x18, what has to be copied
    TBRect m_clip;              // 0x1c
    int m_pitch;                // 0x2c
    int m_width;                // 0x30
    int m_height;               // 0x34
    int m_bytesPerPixel;        // 0x38
    int m_originX;              // 0x3c
    int m_originY;              // 0x40
    int m_color;                // 0x44
    unsigned int m_mode;        // 0x48, see SetMode
    int m_unk0x4c;              // 0x4c, the font

    TableImage* GetImage(); // 0x435000
    // p_flags & 0xc turns the image by 90 degrees
    void DrawImageRotated(const TableImage* p_image, int p_x, int p_y, int p_flags); // 0x435450
    void StretchImage(const TableImage* p_image, int p_x, int p_y, int p_width, int p_height,
                      int p_flags); // 0x435740
    void StretchImageRotated(const TableImage* p_image, int p_x, int p_y, int p_width, int p_height,
                             int p_flags); // 0x435c40
    void GetClipEdges(struct tagRECT* p_edges); // 0x4364b0, right and bottom exclusive
    void SetClipEdges(struct tagRECT* p_edges); // 0x4364e0
    void SetClip(int p_x, int p_y, int p_width, int p_height); // 0x436750
};

// only chaos/graph/winbuffer.cpp has the vtable
#ifdef TBWINBUFFER_OWNER
#define TBWINBUFFER_VTABLE
#else
#define TBWINBUFFER_VTABLE __declspec(novtable)
#endif

// buffer behind a window, SIZE 0x6c
// VTABLE: RCRACERS 0x00463660
class TBWINBUFFER_VTABLE TBWinBuffer : public TBBuffer {
public:
    virtual ~TBWinBuffer();
    virtual void Show(const TBRect* p_rect);
    virtual void Lock(int p_select);         // 0x43a520
    virtual void Unlock(int p_select);       // 0x43a560
    virtual void UpdatePalette(int p_flags); // 0x43a670
    virtual void SetPalette(TBPalette* p_palette);
    virtual HDC GetMemoryDC();               // 0x43a920
    virtual void Unk0x20();
    virtual HWND GetWindow();
    virtual void Paint(HWND p_window, HDC p_dc);

    void AllocateImage(); // 0x43a190

    TBWinBuffer(HWND p_window, int p_bitsPerPixel, int p_unk);
    TBWinBuffer(int p_width, int p_height, int p_bitsPerPixel, int p_create); // 0x439fe0

    void SetWindow(HWND p_window); // 0x43a3a0

    HWND m_window; // 0x50
    HDC m_memoryDC;          // 0x54
    HBITMAP m_bitmap;        // 0x58
    HBITMAP m_oldBitmap;     // 0x5c
    HDC m_windowDC;          // 0x60
    HPALETTE m_oldPalette;   // 0x64
    int m_lockCount;         // 0x68
};

// the surface the buttons sit on
class TBIPage : public TBWinBuffer {};

// the buffer that draws into p_window, 0 if there is none
TBWinBuffer* FindWinBuffer(HWND p_window);

#endif
