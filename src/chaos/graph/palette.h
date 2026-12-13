#ifndef PALETTE_H
#define PALETTE_H

struct tagPALETTEENTRY;

// colour table of the library, not rebuilt yet; SIZE 0x804
class TBPalette {
public:
    TBPalette(int p_unk0x04, int p_unk0x08);
    TBPalette(const tagPALETTEENTRY* p_entries, int p_first, int p_count);
    void Update();

    unsigned char m_entries[0x400];
    unsigned char m_colors[0x400]; // 0x400
    unsigned int m_handle;         // 0x800
};

#endif
