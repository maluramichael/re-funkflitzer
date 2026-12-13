// TBFontTextControl: the text of a box in a font resource
// NO-EH (the original has no unwind tables here)
#define TBRECT_PLAIN // see chaos/gui/button.h
#include "chaos/graph/surface.h"
#include "chaos/graph/tbbuffer.h"
#include "menus/widgets.h"
#include "util/string.h"

char* __fastcall FindChar(const char* p_text, char p_char); // 0x43c770

// the fifth virtual of the text controls; kept apart, one more virtual in widgets.h changes other code
class TBFontTextLine : public TBFontTextControl {
public:
    virtual void DrawString(const char* p_text, int p_x, int p_y, int p_length); // vtable+0x10
};

// FUNCTION: RCRACERS 0x0043cd30
int TBFontTextControl::GetWidth(const char* p_text, int p_length)
{
    if (p_text && *p_text) {
        if (!m_font) {
            m_font = (TBFont*) ((TBBuffer*) g_winBuffer)->m_unk0x4c;
        }
        if (m_font) {
            int width = m_font->GetWidth(p_text, p_length, 1);
            // a '&' underlines the next character and takes no room
            if (m_flags & 0x40) {
                const char* end = p_text + (p_length > 0 ? p_length : StringLength(p_text));
                int mark = m_font->GetWidth("&&", -1, 1) - m_font->GetWidth("&", -1, 1);
                const char* found = FindChar(p_text, '&');
                while (found && found < end) {
                    if (*++found == '&') {
                        found++;
                    }
                    width -= mark;
                    found = FindChar(found, '&');
                }
            }
            return width;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043ce00
int TBFontTextControl::GetHeight(const char* p_text, int p_length)
{
    TBFont* font = m_font;
    if (p_text && *p_text) {
        if (!font) {
            font = (TBFont*) ((TBBuffer*) g_winBuffer)->m_unk0x4c;
        }
        if (font) {
            return font->GetHeight(p_text, p_length);
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043ce40
void TBFontTextLine::DrawString(const char* p_text, int p_x, int p_y, int p_length)
{
    TBFont* font = m_font;
    if (p_text && *p_text && p_length) {
        if (!font) {
            font = (TBFont*) ((TBBuffer*) g_winBuffer)->m_unk0x4c;
        }
        if (font) {
            const char* end = p_text + (p_length > 0 ? p_length : StringLength(p_text));

            if ((m_flags & 0x40) && FindChar(p_text, '&') && FindChar(p_text, '&') < end) {
                const char* found = FindChar(p_text, '&');
                while (found && found < end - 1) {
                    font->DrawString((TBBuffer*) g_winBuffer, p_text, p_x, p_y, found - p_text);
                    p_x += font->GetWidth(p_text, found - p_text, 1);
                    p_text = ++found;

                    if (*p_text != '&') {
                        char letter[2];
                        letter[0] = *p_text;
                        letter[1] = 0;
                        int width = font->GetWidth(letter, -1, 1);
                        int line = font->GetWidth("_", -1, 1);

                        if (width && line) {
                            RECT clip;
                            ((TBBuffer*) g_winBuffer)->GetClipEdges(&clip);
                            RECT rect;
                            rect.left = clip.left;
                            rect.top = clip.top;
                            rect.right = width + p_x;
                            rect.bottom = clip.bottom;
                            if (width <= line - 2) {
                                rect.right++;
                            }
                            if (rect.right >= rect.left) {
                                ((TBBuffer*) g_winBuffer)->SetClipEdges(&rect);
                                font->DrawString((TBBuffer*) g_winBuffer, "_", p_x - (width <= line - 2), p_y, -1);
                                ((TBBuffer*) g_winBuffer)->SetClipEdges(&clip);
                            }
                        }
                    }

                    found = FindChar(*p_text ? p_text + 1 : 0, '&');
                }
                font->DrawString((TBBuffer*) g_winBuffer, p_text, p_x, p_y, end - p_text);
            }
            else {
                font->DrawString((TBBuffer*) g_winBuffer, p_text, p_x, p_y, p_length);
            }
        }
    }
}
