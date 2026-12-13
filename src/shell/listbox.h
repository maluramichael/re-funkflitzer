#ifndef SHELL_LISTBOX_H
#define SHELL_LISTBOX_H

#include "chaos/graph/tbbuffer.h"
#include "chaos/gui/textlayout.h"
#include "chaos/io/bfile.h"

// the list boxes of the shell, class names from the RTTI of the original, other names invented

// the font of a list: TBTextControl with the call that puts one line on the page
class TBItemTextControl : public TBTextControl {
public:
    virtual void DrawAt(const char* p_text, int p_x, int p_y, int p_length); // vtable+0x10
};

// a list of lines, the subclasses draw them; SIZE 0x98
// VTABLE: RCRACERS 0x00462ba4
class MyListBox : public TBIButton {
public:
    MyListBox(TBIPage* p_page, int p_type, TBFile* p_file); // 0x4081c0

    virtual void Draw();
    virtual unsigned int OnInput(unsigned int p_input);
    // p_state: 1 pointed at, 2 selected, 4 both, 8 erase, 0x10 the whole box
    virtual int DrawItem(int p_index, int p_state) = 0;       // vtable+0x28
    virtual int GetItemRect(int p_index, TBRect* p_rect) = 0; // vtable+0x2c
    virtual int Select(int p_index);                          // vtable+0x30

    int m_count;         // 0x70
    int m_shown;         // 0x74, lines on the page
    int m_pageSize;      // 0x78
    int m_top;           // 0x7c, first line on the page
    int m_selected;      // 0x80
    int m_drawnSelected; // 0x84
    int m_hover;         // 0x88, line under the pointer
    int m_drawnHover;    // 0x8c
    int m_drawnTop;      // 0x90
    int m_drawnRedraw;   // 0x94, m_redraw counts the changes
};

// lines of text from a callback or a string table; SIZE 0xbc
class MyStringListBox : public MyListBox {
public:
    MyStringListBox(TBIPage* p_page, int p_type, TBFile* p_file); // 0x407b70

    virtual bool Save(TBFile* p_file);
    virtual int DrawItem(int p_index, int p_state);
    virtual int GetItemRect(int p_index, TBRect* p_rect);
    virtual const char* GetText(int p_index);    // vtable+0x34
    virtual int FindText(const char* p_text);    // vtable+0x38

    int GetFontType(); // 0x407d00, 1 = font, 2 = bitmap font, 0 = neither

    int m_textColor;                             // 0x98
    int m_selectedColor;                         // 0x9c
    int m_hoverColor;                            // 0xa0
    int m_bothColor;                             // 0xa4
    int m_backColor;                             // 0xa8, -1 = the picture of the button
    int m_firstString;                           // 0xac, id of the first line in the string table
    TBItemTextControl* m_font;                   // 0xb0
    const char*(__fastcall* m_getText)(int p_index);  // 0xb4
    int(__fastcall* m_findText)(const char* p_text);  // 0xb8
};

// TBFile with the call that writes a string
class TBStringFile : public TBFile {
public:
    int WriteString(const char* p_text, unsigned int p_size); // 0x43bbc0
};


// writes a number of a control into the page file
inline void WriteInt(TBFile* p_file, int p_value)
{
    p_file->Write(&p_value, 4);
}

#endif
