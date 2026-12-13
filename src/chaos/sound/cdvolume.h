#ifndef CDVOLUME_H
#define CDVOLUME_H

#include <windows.h>

// the volume of the music CD, through the mixer or the aux device; names invented
class CDVolume {
public:
    float Get(); // 0x40d660, 0 to 1
    void Open(); // 0x40d720

    char m_unk0x00[8];
    HWND m_window; // 0x08, told when the mixer changes
};

#endif
