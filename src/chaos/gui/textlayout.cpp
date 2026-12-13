// breaks a text into lines; the result of the last call is kept
#define TBRECT_PLAIN // see chaos/gui/button.h
#include "chaos/gui/textlayout.h"

// the box of the last call; novtable: it is set up by the constructor of the base class alone
class __declspec(novtable) CachedTextControl : public TBTextControl {
public:
    CachedTextControl() : TBTextControl(0, 7) {}
    // ponytail: a static without effect, it is what puts the guard of the original into the destructor thunk
    ~CachedTextControl() { static int s_destroyed = s_destroyed; }
};

// GLOBAL: RCRACERS 0x010df230
TextLayout g_cachedLayout(0, 0);

// GLOBAL: RCRACERS 0x010df23c
const char* g_lines[501];

// GLOBAL: RCRACERS 0x010dfa10
CachedTextControl g_cachedBox;

// SYNTHETIC: RCRACERS 0x00449af0
// $E2

// SYNTHETIC: RCRACERS 0x00449b00
// $E1

// SYNTHETIC: RCRACERS 0x00449b10
// $E7

// SYNTHETIC: RCRACERS 0x00449b20
// $E4

// SYNTHETIC: RCRACERS 0x00449b30
// $E6

// SYNTHETIC: RCRACERS 0x00449b40
// $E5

static inline int Bottom(TBTextControl* p_box, int p_extra)
{
    return p_box->m_height + p_extra;
}

// FUNCTION: RCRACERS 0x00449b60
TextLayout::TextLayout(TBTextControl* p_box, bool p_force)
{
    m_width = 0;
    m_height = 0;
    m_lines = 0;
    Arrange(p_box, p_force);
}

// FUNCTION: RCRACERS 0x00449b90
bool TextLayout::Arrange(TBTextControl* p_box, bool p_force)
{
    if (!p_box || !p_box->m_text) {
        return false;
    }

    if (!p_force && g_cachedBox.m_width == p_box->m_width
        && g_cachedBox.m_height == p_box->m_height && g_cachedBox.m_flags == p_box->m_flags
        && g_cachedBox.m_firstLine == p_box->m_firstLine && g_cachedBox.m_text == p_box->m_text
        && g_lines[0] == p_box->m_text && *(void**) &g_cachedBox == *(void**) p_box) {
        *this = g_cachedLayout;
        return true;
    }

    *(TBRect*) &g_cachedBox.m_x = *(const TBRect*) &p_box->m_x;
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

        if ((lineWidth || y) && wordWidth + lineWidth > p_box->m_width) {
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
