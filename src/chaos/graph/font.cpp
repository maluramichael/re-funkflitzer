struct FontData {
    char m_unk0x00[0x0c];
    int m_height; // 0x0c
    char m_unk0x10[0x10];
    unsigned char* m_widths; // 0x20, one byte per character
};

class Font {
public:
    int GetTextWidth(const unsigned char* p_text);

    FontData* m_data;      // 0x00
    unsigned int m_bold : 1; // 0x04
};

// FUNCTION: RCRACERS 0x0044c900
int Font::GetTextWidth(const unsigned char* p_text)
{
    if (m_data && p_text) {
        int width = 0;
        unsigned char* widths = m_data->m_widths;

        while (*p_text) {
            width += widths[*p_text++];
        }

        if (m_bold == 1) {
            width += m_data->m_height >> 3;
        }

        return width;
    }

    return 0;
}
