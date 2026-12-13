#ifndef EDITBUTTON_H
#define EDITBUTTON_H

#include <windows.h>

#include "chaos/gui/button.h"

// a text field: a Windows edit control on a page, name from the RTTI of the original, SIZE 0x88
// VTABLE: RCRACERS 0x004637d8
class TBIEditButton : public TBIButton {
public:
    TBIEditButton(TBIPage* p_page, int p_type, TBFile* p_file);

    virtual void Draw();
    virtual unsigned int OnInput(unsigned int p_input);
    virtual ~TBIEditButton();
    virtual void Move(int p_dx, int p_dy, unsigned char p_keepOrigin);
    virtual void Resize(int p_dx, int p_dy, unsigned char p_keepOrigin);
    virtual void Enable(unsigned char p_enable);
    virtual int GetPropertyPage(_PROPSHEETPAGEA* p_page);
    virtual bool Save(TBFile* p_file);

    void CreateControl();

    HWND m_window;        // 0x70
    char* m_text;         // 0x74
    unsigned int m_style; // 0x78, style of the edit control
    int m_maxLength;      // 0x7c, size of m_text
    int m_textColor;      // 0x80, colour of the page
    int m_backColor;      // 0x84
};

// the edit field (type 4) with this id
TBIButton* __fastcall FindButton(int p_id, int p_unk0x28);

// destroy a control together with the buffer that draws into it
void DestroyControl(HWND p_window);

// a key or character for the game, taken from the window that got it
void HandleKeyMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);

// shows one of the pointers of the library
int SetPointer(int p_pointer, unsigned int p_priority);

// colours of the edit field p_id, only if flag 0x100 is set
void __fastcall SetEditColors(int p_id, int p_textColor, int p_backColor);

// WM_COMMAND and WM_CTLCOLOREDIT of the window that holds the edit fields
LRESULT CALLBACK HandleEditMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);

// decimal number of a text (not rebuilt yet)
int __fastcall StringToInt(const char* p_text);

// "0x.." is read as hex
int __fastcall ParseNumber(const char* p_text);

extern HINSTANCE g_instance;
extern HPALETTE g_palette;
extern int g_unk0x010dbee4;
extern int g_unk0x010dee00;
extern int g_fileVersion; // of the file that is being loaded

#endif
