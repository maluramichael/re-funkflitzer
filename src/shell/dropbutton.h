#ifndef SHELL_DROPBUTTON_H
#define SHELL_DROPBUTTON_H

#include "shell/controls.h"

// the lines of a bevel along the edges of a member rectangle; macros, the original reads the members
// again for every line
#define DRAW_TOP_LEFT(rect)                                                                  \
    DrawLineInBuffer((rect).m_x, (rect).m_y + 1, (rect).m_x + (rect).m_width - 2, (rect).m_y + 1);     \
    DrawLineInBuffer((rect).m_x, (rect).m_y + 1, (rect).m_x, (rect).m_y + (rect).m_height - 2)
#define DRAW_BOTTOM_RIGHT(rect)                                                              \
    DrawLineInBuffer((rect).m_x + (rect).m_width - 2, (rect).m_y + 1, (rect).m_x + (rect).m_width - 2, \
                     (rect).m_y + (rect).m_height - 2);                                          \
    DrawLineInBuffer((rect).m_x + 1, (rect).m_y + (rect).m_height - 2, (rect).m_x + (rect).m_width - 2, \
                     (rect).m_y + (rect).m_height - 2)

// a button that opens a list, name from the RTTI of the original; SIZE 0x134
// VTABLE: RCRACERS 0x0046249c
class DropButton : public TBIButton {
public:
    DropButton(TBIPage* p_page, int p_type, TBFile* p_file); // 0x403570

    virtual void Draw();                                 // 0x404150
    virtual unsigned int OnInput(unsigned int p_input); // 0x4043b0

    void SetLine(int p_x, int p_y, int p_toX, int p_toY);  // 0x403830
    void HideCovered(unsigned char p_open);                // 0x403860
    void DrawList(unsigned char p_open, unsigned char p_bar); // 0x403990

    void DrawLineInBuffer(int p_x, int p_y, int p_toX, int p_toY)
    {
        SetLine(p_x, p_y, p_toX, p_toY);
        m_surface->DrawLine(&m_line);
    }

    int m_visibleLines;     // 0x70
    int m_top;              // 0x74
    int m_selected;         // 0x78
    TBRect m_listRect;      // 0x7c
    TBRect m_buttonRect;    // 0x8c
    TBRect m_arrowRect;     // 0x9c
    TBRect m_upRect;        // 0xac
    TBRect m_downRect;      // 0xbc
    TBRect m_barRect;       // 0xcc
    TBRect m_thumbRect;     // 0xdc
    TBRect m_line;          // 0xec, start in x/y, end in width/height
    unsigned char m_hasText;  // 0xfc
    const char* m_text;       // 0x100
    TBFont* m_font;           // 0x104
    unsigned char m_picking;  // 0x108, closes when the mouse is released
    unsigned char m_needsBar; // 0x109
    unsigned char m_dragging; // 0x10a, the thumb
    int m_scrollStep;         // 0x10c, while a part of the bar is held
    DWORD m_repeatTime;       // 0x110
    int m_thumbOffset;        // 0x114
    int m_dragOffset;         // 0x118
    int m_backColor;          // 0x11c
    int m_frameColor;         // 0x120
    int m_textColor;          // 0x124
    int m_userData;           // 0x128
    int m_count;              // 0x12c
    void(__fastcall* m_drawItem)(TBBuffer* p_buffer, TBRect* p_rect, int p_index, unsigned char p_selected,
                                 int p_userData); // 0x130
};

#endif
