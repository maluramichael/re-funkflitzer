#ifndef SHELL_GAMESCREEN_H
#define SHELL_GAMESCREEN_H

#include "chaos/graph/palette.h"

// g_unk0x0046ff80, the screen behind the menus and the race; SIZE 0x808, member names invented.
// shell/library.h calls two of its methods as TrackScreen.
struct Unk0x0046ff80 {
    Unk0x0046ff80();  // 0x409bc0
    ~Unk0x0046ff80(); // nothing to do

    void Unk0x00409c10(); // waits and handles the window messages
    void Unk0x00409c60(); // one frame of the race
    void Unk0x00409d60();
    void Unk0x00409d70(); // shows what changed

    unsigned char m_hasPalette; // a palette waits for the next frame
    TBPalette m_palette;        // 0x04
};

// more of TBPalette, not rebuilt yet
struct PaletteColors : public TBPalette {
    TBPalette* CopyColors(const TBPalette* p_source); // 0x439a40
};


extern Unk0x0046ff80 g_unk0x0046ff80; // 0x46ff80

#endif
