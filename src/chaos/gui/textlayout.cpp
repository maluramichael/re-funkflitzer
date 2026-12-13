// breaks a text into lines; the result of the last call is kept
#include "chaos/gui/textlayout.h"

// the fields of the TextBox of the last call, m_vtable stands for the vtable pointer
struct CachedBox {
    void* m_vtable;
    TextArea m_area;
    const char* m_text;
    unsigned int m_flags;
    int m_firstLine;
};

// GLOBAL: RCRACERS 0x010df230
TextLayout g_cachedLayout;

// GLOBAL: RCRACERS 0x010df23c
const char* g_lines[501];

// GLOBAL: RCRACERS 0x010dfa10
CachedBox g_cachedBox;

static inline int Bottom(TextBox* p_box, int p_extra)
{
    return p_box->m_area.height + p_extra;
}

// FUNCTION: RCRACERS 0x00449b90
bool TextLayout::Arrange(TextBox* p_box, bool p_force)
{
    if (!p_box || !p_box->m_text) {
        return false;
    }

    if (!p_force && g_cachedBox.m_area.width == p_box->m_area.width
        && g_cachedBox.m_area.height == p_box->m_area.height && g_cachedBox.m_flags == p_box->m_flags
        && g_cachedBox.m_firstLine == p_box->m_firstLine && g_cachedBox.m_text == p_box->m_text
        && g_lines[0] == p_box->m_text && g_cachedBox.m_vtable == *(void**) p_box) {
        *this = g_cachedLayout;
        return true;
    }

    g_cachedBox.m_area = p_box->m_area;
    g_cachedBox.m_text = p_box->m_text;
    g_cachedBox.m_flags = p_box->m_flags;
    g_cachedBox.m_firstLine = p_box->m_firstLine;
    g_cachedLayout.m_width = 0;
    g_cachedLayout.m_height = 0;
    g_cachedLayout.m_lines = 0;

    int y = 0;
    int lineWidth = 0;
    unsigned int lines = 0;
    const char** line = g_lines;
    int skip = p_box->m_firstLine;
    const char* start = p_box->m_text;
    const char* cursor = p_box->m_text;
    int spaceWidth = p_box->GetWidth(" ", -1);
    int defaultHeight = p_box->GetHeight(" ", -1);
    int extra = p_box->m_flags & 0x80 ? defaultHeight : 0;
    int lineHeight = defaultHeight;
    int done = 0;

    for (; *cursor && lines < 500 && !done;) {
        int wordWidth;
        int wordHeight;
        int length = p_box->NextWord(cursor, &wordWidth, &wordHeight);

        if (y + lineHeight > Bottom(p_box, extra) || y + wordHeight > Bottom(p_box, extra)) {
            lines--;
            break;
        }

        if ((lineWidth || y) && wordWidth + lineWidth > p_box->m_area.width) {
            if (skip) {
                skip--;
                start = cursor;
                lineHeight = defaultHeight;
            }
            else {
                y += lineHeight;
                *line++ = start;
                start = cursor;
                lineHeight = defaultHeight;
                lines++;

                if (!(p_box->m_flags & 1) || y + lineHeight > Bottom(p_box, extra)
                    || y + wordHeight > Bottom(p_box, extra)) {
                    lines--;
                    break;
                }
            }
        }

        if (lineHeight < wordHeight) {
            lineHeight = wordHeight;
        }

        cursor += length;
        lineWidth = p_box->GetWidth(start, cursor - start);

        if (lineWidth > g_cachedLayout.m_width) {
            g_cachedLayout.m_width = lineWidth;
        }

        // the blanks and line breaks behind the word
        while (*cursor && (unsigned char) *cursor <= ' ' && y + lineHeight <= Bottom(p_box, extra)) {
            const char* next = cursor + 1;

            if (*cursor == '\n') {
                if (skip) {
                    lineHeight = defaultHeight;
                    skip--;
                    start = next;
                    lineWidth = 0;
                }
                else {
                    y += lineHeight;
                    lineHeight = defaultHeight;
                    lineWidth = 0;
                    *line++ = start;
                    start = next;
                    lines++;

                    if (!(p_box->m_flags & 1)) {
                        lines--;
                        done = 1;
                        break;
                    }
                }
            }
            else if (*cursor == ' ') {
                lineWidth += spaceWidth;
            }

            cursor++;
        }
    }

    int height = !*cursor && cursor > p_box->m_text && cursor[-1] != '\n' ? y + lineHeight : y;

    line[0] = start;
    line[1] = 0;
    g_cachedLayout.m_lines = lines + 1;


    if (!height) {
        height = defaultHeight;
    }

    g_cachedLayout.m_height = height;
    *this = g_cachedLayout;
    return true;
}
