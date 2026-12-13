#ifndef SHELL_CONTROLS_H
#define SHELL_CONTROLS_H

// the parts of the GUI library (tbShell) that only the shell uses, not rebuilt yet; the classes are
// in chaos/ and menus/widgets.h, names of the functions invented

#include "chaos/gui/editbutton.h"
#include "menus/widgets.h"

class TBStringTable {
public:
    virtual void Release();
};

class TBFrameList {
public:
    void GetRect(int p_frame, TBRect* p_rect); // 0x43e280
};

// the start of a TBFile (chaos/io/bfile.h) as the buttons use it
struct PictureFile {
    char m_unk0x00[0x10];
    TBFrameList* m_frames; // 0x10
};

TBHotspot* __fastcall FindControls(TBHotspot* p_list, int p_page, unsigned int p_flags);      // 0x433450
void __fastcall ClearControlFlags(unsigned int p_flags, int p_id, int p_page);                // 0x432f70
void __fastcall AddControl(TBHotspot* p_control);                                             // 0x432cd0
void __fastcall RemoveControl(int p_id, int p_page);                                          // 0x432e00
void __fastcall PressControl(int p_id, int p_page);                                           // 0x433300
void __fastcall ShowControl(int p_id, unsigned char p_hide);                                  // 0x43bda0
void ResetMouse();                                                                            // 0x438fd0
void __fastcall GetMousePos(TBBuffer* p_buffer, int* p_x, int* p_y);                          // 0x438ff0

TBFont* __fastcall CreateFontResource(HFONT p_font, int p_unk);                               // 0x433940
void __fastcall LoadStringTable(int p_id, const char* p_path, int p_unk);                     // 0x43c970
TBStringTable* __fastcall FindStringTable(int p_id);                                          // 0x43cc50
const char* __fastcall GetTableString(int p_id);                                              // 0x43cc90

extern TBHotspot* g_controlList;   // 0x10dae08
extern int g_mouseX;               // 0x10dbf20
extern int g_mouseY;               // 0x10dbf24
extern int g_unk0x010dbf54;        // 0x10dbf54
extern TBBuffer* g_mouseBuffer;    // 0x10dbf5c, the window under the mouse
extern int g_unk0x010dbf64;        // 0x10dbf64, last key
extern HBRUSH g_tooltipBrush;      // 0x10dbedc
extern HWND g_window;              // 0x10dbefc
extern HINSTANCE g_instance;       // 0x10dca10

#endif
