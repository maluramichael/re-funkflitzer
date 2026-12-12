// text output with one bit per pixel fonts
#include "chaos/graph/font.h"
#include "chaos/io/resource.h"

// GLOBAL: RCRACERS 0x0046df58
unsigned char g_shadowColor;

// GLOBAL: RCRACERS 0x010f4518
int g_charColor;

// GLOBAL: RCRACERS 0x010f451c
int g_textColor;

// FUNCTION: RCRACERS 0x0044c890
bool Font::Load(const char* p_name)
{
    m_data = (FontData*) g_resources.Load(p_name, 0, 0, 0);

    if (m_data) {
        m_data->m_offsets = (int*) ((char*) m_data->m_offsets + (int) m_data);
        m_data->m_widths += (int) m_data;
        m_data->m_bits += (int) m_data;
        m_flags = 1;
    }

    return m_data != 0;
}

// FUNCTION: RCRACERS 0x0044c8e0
void Font::Free()
{
    if (m_data) {
        FreeResource(m_data);
        m_data = 0;
    }
}

// FUNCTION: RCRACERS 0x0044c900
int Font::GetTextWidth(const unsigned char* p_text)
{
    if (m_data && p_text) {
        int width = 0;
        unsigned char* widths = m_data->m_widths;

        while (*p_text) {
            width += widths[*p_text++];
        }

        if ((m_flags & 1) == 1) {
            width += m_data->m_height >> 3;
        }

        return width;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044c960
int Font::DrawChar(int p_x, int p_y, unsigned char p_char)
{
    if (m_data) {
        int index = p_char - m_data->m_first;

        if (index >= 0 && index < m_data->m_count) {
            unsigned int width = m_data->m_widths[p_char];

            if (width) {
                int height = m_data->m_height;

                if (p_char == ' ') {
                    return width;
                }

                int drawWidth = width;

                if ((m_flags & 1) == 1) {
                    drawWidth = (height >> 3) + width;
                }

                if (p_x < 0 || p_y < 0 || p_x + drawWidth > g_screen.m_first.m_width || p_y + height > g_screen.m_first.m_height) {
                    return width;
                }

                unsigned char shadow = g_shadowColor;
                unsigned char* bits = m_data->m_offsets[index] + m_data->m_bits;
                g_charColor = g_textColor;
                int color = g_charColor;

                for (int y = 0; y < height; y++, bits++) {
                    unsigned char* dest = g_screen.m_first.m_pixels + g_screen.m_first.m_lines[p_y + y] + p_x;
                    int pending = 0; // shadow pixels still to set behind the last bold pixel
                    unsigned char mask = 0x80;

                    for (unsigned int x = 0; x < width; x++) {
                        if (!mask) {
                            mask = 0x80;
                            bits++;
                        }

                        if (*bits & mask) {
                            *dest = g_charColor;

                            if ((m_flags & 1) == 1) {
                                pending = m_data->m_height >> 3;
                            }
                        } else if (pending) {
                            *dest = shadow;
                            pending--;
                        }

                        dest++;
                        mask >>= 1;
                    }

                    for (; pending; pending--) {
                        *dest++ = shadow;
                    }
                }

                g_charColor = color;
                return width;
            }
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044cb00
int Font::DrawText(const Point* p_pos, const char* p_text, int p_color)
{
    g_textColor = p_color;
    int x = p_pos->x;

    if (p_text) {
        const unsigned char* text = (const unsigned char*) p_text;

        while (*text) {
            x += DrawChar(x, p_pos->y, *text++);
        }
    }

    if ((m_flags & 1) == 1) {
        x += m_data->m_height >> 3;
    }

    return x;
}
