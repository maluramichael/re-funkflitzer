#ifndef SHELL_STRINGLISTBOX_H
#define SHELL_STRINGLISTBOX_H

// the list box filled from a string table, class names from the RTTI of the original

#include "shell/myeditbutton.h"

// 0x4081c0 and following, only what MyStringListBox needs; SIZE 0x98
class MyListBox : public TBIButton {
public:
    MyListBox(TBIPage* p_page, int p_type, TBFile* p_file); // 0x4081c0

    char m_unk0x70[0x08];
    int m_unk0x78;
    char m_unk0x7c[0x1c];
};

// VTABLE: RCRACERS 0x00462b64
class MyStringListBox : public MyListBox {
public:
    MyStringListBox(TBIPage* p_page, int p_type, TBFile* p_file);
    virtual ~MyStringListBox();

    int GetFontType(); // 1 = font, 2 = bitmap font

    int m_unk0x98;         // 0x98
    int m_unk0x9c;         // 0x9c
    int m_unk0xa0;         // 0xa0
    int m_unk0xa4;         // 0xa4
    int m_unk0xa8;         // 0xa8
    int m_tableId;         // 0xac, string table of the entries
    TBTextControl* m_font; // 0xb0
    int m_unk0xb4;         // 0xb4
    int m_unk0xb8;         // 0xb8
};

#endif
