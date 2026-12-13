// TBTextControl: what all text boxes do alike
// NO-EH (the original has no unwind tables here)
#include "shell/myeditbutton.h"

extern const char* g_lines[501]; // 0x10df23c, chaos/gui/textlayout.cpp

// the end of a line without the blanks behind it
inline const char* TrimEnd(const char* p_start, const char* p_end)
{
    if (p_end) {
        p_end--;
        while (p_end > p_start && (unsigned char) *p_end <= ' ') {
            p_end--;
        }
        p_end++;
    }
    return p_end;
}

// FUNCTION: RCRACERS 0x0043d060
TBTextControl::TBTextControl(const char* p_text, unsigned int p_flags)
{
    memset(&m_text, 0, 3 * sizeof(int));
    m_text = p_text;
    m_flags = p_flags;
}

// FUNCTION: RCRACERS 0x0043d0a0
int TBTextControl::NextWord(const char* p_text, int* p_width, int* p_height)
{
    if (!p_text) {
        return 0;
    }

    int length = 0;
    while ((unsigned char) p_text[length] > ' ') {
        length++;
    }

    *p_width = GetWidth(p_text, length);
    *p_height = GetHeight(p_text, length);
    return length;
}

// FUNCTION: RCRACERS 0x0043d0f0
int TBTextControl::GetWidth(const char* p_text, int p_length)
{
    int width = 0;
    while (p_length && p_text && *p_text) {
        p_text++;
        p_length--;
        width++;
    }
    return width;
}

// FUNCTION: RCRACERS 0x0043d120
int TBTextControl::GetHeight(const char* p_text, int p_length)
{
    return p_text != 0;
}

// FUNCTION: RCRACERS 0x0043d130
void TBTextControl::Draw()
{
    TextLayout layout(0, 0);
    if (layout.Arrange(this, 0)) {
        int x = m_x;
        int y = m_y;

        if (m_flags & 0x22) {
            x += (m_width - layout.m_width) / 2;
        }
        if (m_flags & 4) {
            y += (m_height - layout.m_height) / 2;
        }

        const char** line = g_lines;
        int lines = layout.m_lines;

        while (*line && lines--) {
            const char* end = TrimEnd(line[0], line[1]);
            int length = end ? end - *line : -1;
            int offset = 0;

            if (m_flags & 0x30) {
                offset = layout.m_width - GetWidth(*line, length);
                if (m_flags & 0x20) {
                    offset /= 2;
                }
                else if (!(m_flags & 2)) {
                    offset += m_width - layout.m_width;
                }
            }

            char first = **line;
            if (first && first != '\n') {
                ((MyTextControl*) this)->DrawString(*line, offset + x, y, length);
            }

            y += GetHeight(*line, length);
            line++;
        }
    }
}

// a box without a font shows nothing
// FUNCTION: RCRACERS 0x0043d280
void MyTextControl::DrawString(const char* p_text, int p_x, int p_y, int p_length)
{
}

// FUNCTION: RCRACERS 0x0043d290
int MyTextControl::GetCharWidth(char p_char)
{
    char text[2];
    text[0] = p_char;
    text[1] = 0;
    return GetWidth(text, -1);
}
