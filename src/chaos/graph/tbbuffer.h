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

// drawing surface of the library, name from the RTTI, not rebuilt yet; novtable: its vtable stays in the original
class __declspec(novtable) TBBuffer {
public:
    virtual ~TBBuffer();                           // vtable+0x00
    virtual void Show(const TBRect* p_rect);       // vtable+0x04
    virtual void Unk0x08();                        // vtable+0x08
    virtual void Unk0x0c();                        // vtable+0x0c
    virtual void Unk0x10(int p_unk);               // vtable+0x10
    virtual void SetPalette(TBPalette* p_palette); // vtable+0x14
    virtual void DrawRect(TBRect* p_rect);         // vtable+0x18
    virtual void Unk0x1c();                        // vtable+0x1c
    virtual void Unk0x20();                        // vtable+0x20
    virtual HWND GetWindow();                      // vtable+0x24
    virtual void Paint(HWND p_window, HDC p_dc);   // vtable+0x28
    virtual void Blit(const TBRect* p_source, TBBuffer* p_target, const TBRect* p_dest); // vtable+0x2c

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
    void AddClip(const TBRect* p_rect, int p_unk); // 0x436ad0
    void DrawLine(const TBRect* p_line);           // 0x436330, from x/y to width/height
    void SetBackColor(int p_color);                // 0x4369f0

    void DrawControl(TBTextControl* p_control);

    int m_type; // 0x04, 2 = window
    char m_unk0x08[0x08];
    TBPaletteSearch* m_palette; // 0x10, 0 with 16 bit colours
    char m_unk0x14[0x1c];
    int m_width;         // 0x30
    int m_height;        // 0x34
    int m_bytesPerPixel; // 0x38
    int m_originX;       // 0x3c
    int m_originY;       // 0x40
    char m_unk0x44[0x0c];
};

// buffer behind a window, SIZE 0x6c
class __declspec(novtable) TBWinBuffer : public TBBuffer {
public:
    TBWinBuffer(HWND p_window, int p_bitsPerPixel, int p_unk);
    TBWinBuffer(int p_width, int p_height, int p_bitsPerPixel, int p_create); // 0x439fe0

    void SetWindow(HWND p_window); // 0x43a3a0

    HWND m_window; // 0x50
    char m_unk0x54[0x18];
};

// the surface the buttons sit on
class TBIPage : public TBWinBuffer {};

// the buffer that draws into p_window, 0 if there is none
TBWinBuffer* FindWinBuffer(HWND p_window);

#endif
