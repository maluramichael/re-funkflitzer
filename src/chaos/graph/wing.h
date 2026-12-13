#ifndef WING_H
#define WING_H

#include <windows.h>

// the functions of WinG, the fast bitmap library of Windows 3.1. On a newer Windows GDI stands in for them
class WinG {
public:
    WinG();
    ~WinG();

    static HDC(WINAPI* m_createDC)();
    static HBITMAP(WINAPI* m_createBitmap)(HDC p_dc, const BITMAPINFO* p_info, void** p_bits);
    static UINT(WINAPI* m_setColorTable)(HDC p_dc, UINT p_first, UINT p_count, const RGBQUAD* p_colors);
    static UINT(WINAPI* m_getColorTable)(HDC p_dc, UINT p_first, UINT p_count, RGBQUAD* p_colors);
    static BOOL(WINAPI* m_bitBlt)(HDC p_dest, int p_x, int p_y, int p_width, int p_height, HDC p_source,
                                  int p_sourceX, int p_sourceY);
    static BOOL(WINAPI* m_stretchBlt)(HDC p_dest, int p_x, int p_y, int p_width, int p_height, HDC p_source,
                                      int p_sourceX, int p_sourceY, int p_sourceWidth, int p_sourceHeight);
    static HMODULE m_module;
};

#endif
