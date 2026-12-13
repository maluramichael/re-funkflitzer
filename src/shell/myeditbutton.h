#ifndef SHELL_MYEDITBUTTON_H
#define SHELL_MYEDITBUTTON_H

// the edit field the shell draws itself, class names from the RTTI of the original, members and
// method names invented

#include "shell/controls.h"

// the subclasses of TBTextControl can also draw a single line; kept apart from textlayout.h, more
// virtuals there change the code of other files
class MyTextControl : public TBTextControl {
public:
    virtual void DrawString(const char* p_text, int p_x, int p_y, int p_length); // vtable+0x10
    int GetCharWidth(char p_char);                                                // 0x43d290
};

class TBBitmapFont {
public:
    virtual void Release();
};

TBBitmapFont* __fastcall LoadBitmapFont(const char* p_name, int p_unk); // 0x43ebb0

// VTABLE: RCRACERS 0x00462b3c
class TBBitmapTextControl : public TBTextControl {
public:
    TBBitmapTextControl(TBBitmapFont* p_font) : TBTextControl(0, 7)
    {
        m_font = p_font;
    }

    ~TBBitmapTextControl() {}
    virtual int GetWidth(const char* p_text, int p_length);  // 0x43e910
    virtual int GetHeight(const char* p_text, int p_length); // 0x43e980

    TBBitmapFont* m_font; // 0x20
};

// VTABLE: RCRACERS 0x00462b04
class MyEditButton : public TBIButton {
public:
    MyEditButton(TBIPage* p_page, int p_type, TBFile* p_file);

    virtual void Draw();
    virtual unsigned int OnInput(unsigned int p_input);
    virtual ~MyEditButton();
    virtual bool Save(TBFile* p_file);
    virtual void SetFont(int p_type, const char* p_name); // vtable+0x28, 1 = font, 2 = bitmap font
    virtual int GetFontType();                            // vtable+0x2c
    virtual void OnKey(int p_key, int p_char);            // vtable+0x30, 0x406ff0

    void DrawRange(const char* p_begin, char* p_end, int p_x, int p_y, int p_color);
    int GetCharX(int p_index);
    int GetLastVisibleChar();
    int GetCharAt(int p_x);
    void ScrollToCursor();

    char* m_text;            // 0x70, buffer of the caller
    TBTextControl* m_font;   // 0x74
    int m_firstChar;         // 0x78, scrolled to
    int m_selStart;          // 0x7c
    int m_cursor;            // 0x80
    unsigned long m_blinkStart; // 0x84
    unsigned int m_editFlags;   // 0x88, 1 = can be edited, 0x100 = scrolls
    int m_maxLength;            // 0x8c
    int m_textColor;            // 0x90
    int m_backColor;            // 0x94
    int m_selTextColor;         // 0x98
    int m_selBackColor;         // 0x9c
    int m_cursorColor;          // 0xa0
    int m_marginX;              // 0xa4
    int m_marginY;              // 0xa8
};

#endif
