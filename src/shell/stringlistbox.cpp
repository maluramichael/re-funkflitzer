#include <windows.h>

#include "shell/stringlistbox.h"

int __fastcall ReleaseStringTable(int p_id); // 0x43cc30

// FUNCTION: RCRACERS 0x00407b70
MyStringListBox::MyStringListBox(TBIPage* p_page, int p_type, TBFile* p_file) : MyListBox(p_page, p_type, p_file)
{
    memset(&m_unk0x98, 0, 0x24);
    m_unk0x98 = 0;
    m_flags |= 0xc0000000;
    m_unk0xa8 = 0xff;
    m_unk0x9c = 0xa2;
    m_unk0xa0 = 0xe0;
    m_unk0x78 = 10;
}

// SYNTHETIC: RCRACERS 0x00407be0
// MyStringListBox::`scalar deleting destructor'

// FUNCTION: RCRACERS 0x00407c00
MyStringListBox::~MyStringListBox()
{
    if (FindStringTable(m_tableId) && (m_state & 0x80000000)) {
        ReleaseStringTable(m_tableId);
    }
    if (m_font && (m_state & 0x20000000)) {
        if (dynamic_cast<TBFontTextControl*>(m_font)) {
            TBFont* font = ((TBFontTextControl*) m_font)->m_font;
            if (font && (m_state & 0x40000000)) {
                font->Release();
            }
        } else if (dynamic_cast<TBBitmapTextControl*>(m_font)) {
            TBBitmapFont* font = ((TBBitmapTextControl*) m_font)->m_font;
            if (font && (m_state & 0x40000000)) {
                font->Release();
            }
        }
        delete m_font;
    }
}

// FUNCTION: RCRACERS 0x00407d00
int MyStringListBox::GetFontType()
{
    int type = 0;
    if (m_font) {
        if (dynamic_cast<TBFontTextControl*>(m_font)) {
            return 1;
        }
        if (dynamic_cast<TBBitmapTextControl*>(m_font)) {
            type = 2;
        }
    }
    return type;
}
