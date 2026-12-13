#ifndef SHELL_TOOLTIP_H
#define SHELL_TOOLTIP_H

#include <windows.h>

class TBHotspot;

// the help text of one control
struct ToolTipText {
    int m_control; // 0 ends the list
    int m_string;  // id in the string table of the EXE
};

extern ToolTipText g_toolTipTexts[]; // 0x468700

int __fastcall UpdateToolTip(TBHotspot* p_control, int p_value); // 0x402de0
void HideToolTip();                                              // 0x403010
void __fastcall DrawToolTip(TBHotspot* p_control);               // 0x403050
DWORD GetHoverTime();                                            // 0x403520

LRESULT CALLBACK ToolTipWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x4033e0
LRESULT __stdcall LibraryWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x437eb0

#endif
