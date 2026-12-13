#ifndef WINDOWLIB_H
#define WINDOWLIB_H

#include <windows.h>

#include "chaos/graph/bmtable.h"
#include "chaos/graph/tbbuffer.h"

// the parts of the library that only the window uses, not rebuilt yet, names invented

// the frame window becomes g_window
void CreateFrameWindow(const char* p_title, WNDPROC p_proc, DWORD p_style, int p_x, int p_y, int p_width,
                       int p_height); // 0x436e10
HWND CreateViewWindow(const char* p_title, WNDPROC p_proc, DWORD p_style, int p_x, int p_y, int p_width,
                      int p_height); // 0x437150
LRESULT __stdcall LibraryFrameProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x4374c0
char* CopyStringN(char* p_dest, const char* p_source, int p_size); // 0x43c630
char* FindLast(const char* p_text, char p_char);               // 0x43c800
int ChangeDirectory(const char* p_path);                           // 0x4407b0
void FatalError();                                                 // 0x42bcb0
void ResetMenuTimeout();                                              // 0x4051f0
void UpdateMenuBar();                                                 // 0x4055e0
int PauseSound(int p_sound, int p_pause);                          // 0x440b70, -1 = all
void StopDeviceSound(int p_sound);                                 // 0x440a60, -1 = all
void StopSoundStreams();                                           // 0x440e60
int MoveControls(TBBuffer* p_from, TBBuffer* p_to);                // 0x4334f0
void RedrawControls(int p_redraw, int p_id, int p_page);           // 0x432fc0

// a bitmap table as the resource functions hand it out
class LoadedTable {
public:
    virtual void Release();
    TableImage* GetImage(int p_index); // 0x43ed10

    char m_unk0x04[0x28];
    TBPalette* m_palette; // 0x2c
};

class TBBitmapFont;
TBBitmapFont* LoadBitmapFont(const char* p_name, int p_unk); // 0x43ebb0

// TBPalette, one more declaration in its header changes other code
struct PaletteColors : public TBPalette {
    TBPalette* CopyColors(const TBPalette* p_source); // 0x439a40
};

#endif
