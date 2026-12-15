#ifndef TEXTLAYOUT_H
#define TEXTLAYOUT_H

#include "chaos/gui/button.h"

// a text in a box and what it is broken into lines for, name from the RTTI of the original; the font side is
// implemented by the subclasses, method names invented
// VTABLE: RCRACERS 0x004636ac
class TBTextControl : public TBRect {
public:
    TBTextControl(const char* p_text, unsigned int p_flags); // 0x43d060

    // returns the length of the next word and its size in pixels
    virtual int NextWord(const char* p_text, int* p_width, int* p_height); // vtable+0x00
    virtual int GetWidth(const char* p_text, int p_length);                // vtable+0x04
    virtual int GetHeight(const char* p_text, int p_length);               // vtable+0x08
    virtual void Draw();                                                   // vtable+0x0c
    // one line at a position, the base class has no font and draws nothing
    virtual void DrawString(const char* p_text, int p_x, int p_y, int p_length); // vtable+0x10

    const char* m_text;   // 0x14
    unsigned int m_flags; // 0x18, 1 = several lines, 0x80 = one line may hang over the bottom
    int m_firstLine;      // 0x1c, lines skipped at the start
};

// size of a broken text
class TextLayout {
public:
    TextLayout(TBTextControl* p_box, bool p_force);
    bool Arrange(TBTextControl* p_box, bool p_force);

    int m_width;  // 0x00
    int m_height; // 0x04
    int m_lines;  // 0x08
};

#endif
