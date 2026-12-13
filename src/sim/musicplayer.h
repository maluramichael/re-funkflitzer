#ifndef MUSICPLAYER_H
#define MUSICPLAYER_H

#include <windows.h>

// plays the music of the CD, not rebuilt yet, names invented
class MusicPlayer {
public:
    void OnMessage(UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x40d000
    void Open();                                                      // 0x40d050
    void Close();                                                     // 0x40d130
    int GetState();                                                   // 0x40d1c0, 2 = playing, 3 = at the end
    bool Play(int p_track);                                           // 0x40d2d0
    void Stop();                                                      // 0x40d4b0
    void SetVolume(float p_volume);                                   // 0x40d640, 0 to 1
};

extern MusicPlayer g_musicPlayer; // 0x471b60

#endif
