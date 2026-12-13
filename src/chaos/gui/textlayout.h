#ifndef TEXTLAYOUT_H
#define TEXTLAYOUT_H

struct TextArea {
    int x;
    int y;
    int width;
    int height;
};

// a text and the box it is broken into lines for; the font side is implemented by the subclasses
class TextBox {
public:
    // returns the length of the next word and its size in pixels
    virtual int NextWord(const char* p_text, int* p_width, int* p_height) = 0; // vtable+0x00
    virtual int GetWidth(const char* p_text, int p_length) = 0;                // vtable+0x04
    virtual int GetHeight(const char* p_text, int p_length) = 0;               // vtable+0x08

    TextArea m_area;      // 0x04
    const char* m_text;   // 0x14
    unsigned int m_flags; // 0x18, 1 = several lines, 0x80 = one line may hang over the bottom
    int m_firstLine;      // 0x1c, lines skipped at the start
};

// size of a broken text
class TextLayout {
public:
    bool Arrange(TextBox* p_box, bool p_force);

    int m_width;  // 0x00
    int m_height; // 0x04
    int m_lines;  // 0x08
};

#endif
