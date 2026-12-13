#include "chaos/graph/wing.h"

// GLOBAL: RCRACERS 0x010df20c
HDC(WINAPI* WinG::m_createDC)();

// GLOBAL: RCRACERS 0x010df210
HBITMAP(WINAPI* WinG::m_createBitmap)(HDC, const BITMAPINFO*, void**);

// GLOBAL: RCRACERS 0x010df214
UINT(WINAPI* WinG::m_setColorTable)(HDC, UINT, UINT, const RGBQUAD*);

// GLOBAL: RCRACERS 0x010df218
UINT(WINAPI* WinG::m_getColorTable)(HDC, UINT, UINT, RGBQUAD*);

// GLOBAL: RCRACERS 0x010df21c
BOOL(WINAPI* WinG::m_bitBlt)(HDC, int, int, int, int, HDC, int, int);

// GLOBAL: RCRACERS 0x010df220
BOOL(WINAPI* WinG::m_stretchBlt)(HDC, int, int, int, int, HDC, int, int, int, int);

// GLOBAL: RCRACERS 0x010df224
HMODULE WinG::m_module;

// GLOBAL: RCRACERS 0x010df208
WinG g_winG;

// SYNTHETIC: RCRACERS 0x00449850
// $E11

// SYNTHETIC: RCRACERS 0x00449860
// $E8

// SYNTHETIC: RCRACERS 0x00449870
// $E10

// SYNTHETIC: RCRACERS 0x00449880
// $E9

static HDC WINAPI CreateDCWithGdi();
static HBITMAP WINAPI CreateBitmapWithGdi(HDC p_dc, const BITMAPINFO* p_info, void** p_bits);
static UINT WINAPI SetColorTableWithGdi(HDC p_dc, UINT p_first, UINT p_count, const RGBQUAD* p_colors);
static UINT WINAPI GetColorTableWithGdi(HDC p_dc, UINT p_first, UINT p_count, RGBQUAD* p_colors);
static BOOL WINAPI BitBltWithGdi(HDC p_dest, int p_x, int p_y, int p_width, int p_height, HDC p_source,
                                 int p_sourceX, int p_sourceY);
static BOOL WINAPI StretchBltWithGdi(HDC p_dest, int p_x, int p_y, int p_width, int p_height, HDC p_source,
                                     int p_sourceX, int p_sourceY, int p_sourceWidth, int p_sourceHeight);

// FUNCTION: RCRACERS 0x00449890
WinG::WinG()
{
    if (!m_createDC) {
        DWORD version = GetVersion();

        if ((int) (version & 0xff) < 4 && (version & 0x80000000)) {
            m_module = LoadLibraryA("WING32.DLL");

            if (!m_module || !(*(FARPROC*) &m_bitBlt = GetProcAddress(m_module, "WinGBitBlt"))
                || !(*(FARPROC*) &m_createBitmap = GetProcAddress(m_module, "WinGCreateBitmap"))
                || !(*(FARPROC*) &m_createDC = GetProcAddress(m_module, "WinGCreateDC"))
                || !(*(FARPROC*) &m_setColorTable = GetProcAddress(m_module, "WinGSetDIBColorTable"))
                || !(*(FARPROC*) &m_getColorTable = GetProcAddress(m_module, "WinGGetDIBColorTable"))
                || !(*(FARPROC*) &m_stretchBlt = GetProcAddress(m_module, "WinGStretchBlt"))) {
                MessageBoxA(0, "You need to install WinG graphics Libraries\nwhen running this application on Win32s",
                            "Windows 3.1 initialization error", MB_ICONHAND);
            }
        }
        else {
            m_bitBlt = BitBltWithGdi;
            m_createBitmap = CreateBitmapWithGdi;
            m_createDC = CreateDCWithGdi;
            m_setColorTable = SetColorTableWithGdi;
            m_getColorTable = GetColorTableWithGdi;
            m_stretchBlt = StretchBltWithGdi;
        }
    }
}

// FUNCTION: RCRACERS 0x004499c0
static HDC WINAPI CreateDCWithGdi()
{
    return CreateCompatibleDC(0);
}

// FUNCTION: RCRACERS 0x004499d0
static HBITMAP WINAPI CreateBitmapWithGdi(HDC p_dc, const BITMAPINFO* p_info, void** p_bits)
{
    return CreateDIBSection(p_dc, p_info, DIB_RGB_COLORS, p_bits, 0, 0);
}

// FUNCTION: RCRACERS 0x004499f0
static UINT WINAPI SetColorTableWithGdi(HDC p_dc, UINT p_first, UINT p_count, const RGBQUAD* p_colors)
{
    return SetDIBColorTable(p_dc, p_first, p_count, p_colors);
}

// FUNCTION: RCRACERS 0x00449a10
static UINT WINAPI GetColorTableWithGdi(HDC p_dc, UINT p_first, UINT p_count, RGBQUAD* p_colors)
{
    return GetDIBColorTable(p_dc, p_first, p_count, p_colors);
}

// FUNCTION: RCRACERS 0x00449a30
static BOOL WINAPI BitBltWithGdi(HDC p_dest, int p_x, int p_y, int p_width, int p_height, HDC p_source, int p_sourceX,
                                 int p_sourceY)
{
    return BitBlt(p_dest, p_x, p_y, p_width, p_height, p_source, p_sourceX, p_sourceY, SRCCOPY);
}

// FUNCTION: RCRACERS 0x00449a70
static BOOL WINAPI StretchBltWithGdi(HDC p_dest, int p_x, int p_y, int p_width, int p_height, HDC p_source,
                                     int p_sourceX, int p_sourceY, int p_sourceWidth, int p_sourceHeight)
{
    return StretchBlt(p_dest, p_x, p_y, p_width, p_height, p_source, p_sourceX, p_sourceY, p_sourceWidth,
                      p_sourceHeight, SRCCOPY);
}

// FUNCTION: RCRACERS 0x00449ab0
WinG::~WinG()
{
    m_bitBlt = 0;
    m_createBitmap = 0;
    m_createDC = 0;
    m_setColorTable = 0;
    m_getColorTable = 0;
    m_stretchBlt = 0;

    if (m_module) {
        FreeLibrary(m_module);
        m_module = 0;
    }
}
