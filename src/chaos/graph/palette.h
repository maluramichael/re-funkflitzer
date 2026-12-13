#ifndef PALETTE_H
#define PALETTE_H

struct tagPALETTEENTRY;

// entry of the palette closest to p_rgb (bmp.cpp)
int FindColor(const tagPALETTEENTRY* p_palette, const unsigned char* p_rgb);

// palette indices of the fixed colours, see FindFixedColors
extern int g_fixedColorIndex[17];

void FindFixedColors(const tagPALETTEENTRY* p_palette);
void ApplyGamma(tagPALETTEENTRY* p_palette, int p_first, double p_gamma, int p_last);
int GammaValue(unsigned char p_value, double p_exponent);

// colour table of the library, not rebuilt yet; SIZE 0x804
class TBPalette {
public:
    TBPalette(const char* p_file, bool p_system); // 0x439960, p_file 0 = empty, p_system: system colours
    TBPalette(const tagPALETTEENTRY* p_entries, int p_first, int p_count);
    void Update();
// only for winbuffer.cpp and tbpalette.cpp
#ifdef TBPALETTE_COPY
    TBPalette(const TBPalette* p_source); // 0x439a10
#endif
// only for shell/app.cpp: one more declaration here changes the code of Track::OnLoading
#ifdef TBPALETTE_DESTRUCTOR
    ~TBPalette() {}
#endif

    unsigned char m_entries[0x400];
    unsigned char m_colors[0x400]; // 0x400
    unsigned int m_handle;         // 0x800
};

#endif
