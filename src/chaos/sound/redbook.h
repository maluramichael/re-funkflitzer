#ifndef REDBOOK_H
#define REDBOOK_H

#include <windows.h>
#include <mmsystem.h>

// the music CD: playing through MCI, its volume through the mixer or the aux device.
// Name from the RTTI of the original, SIZE 0x24
// VTABLE: RCRACERS 0x00462ca8
class Redbook {
public:
    Redbook(); // 0x40cf80

    virtual bool PlayTrack(int p_track); // 0x40d2d0
    virtual bool PlayAll();              // 0x40d3c0
    virtual void Stop();                 // 0x40d4b0
    virtual void Pause();                // 0x40d4e0
    virtual void Resume();               // 0x40d560
    virtual void CheckEnd();             // 0x40cfa0, repeats what has ended

    void OnMessage(UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x40d000
    bool OpenDevice();                                                // 0x40d050
    void Close();                                                     // 0x40d130
    int GetStatus();                  // 0x40d1c0, 0 closed, 1 error, 2 playing, 3 stopped, 4 paused, 5 open lid
    unsigned int GetTrackCount();     // 0x40d280
    void ApplyVolume(float p_volume); // 0x40d5c0, 0 to 1
    void SetVolume(float p_volume);   // 0x40d640
    float Get();                      // 0x40d660, the volume, 0 to 1
    void Open();                      // 0x40d720, the volume control
    void ShowError(MCIERROR p_error);

    UINT m_device;           // 0x04
    HWND m_window;           // 0x08, told when the mixer changes or a track ends
    unsigned char m_isOpen;  // 0x0c
    unsigned char m_paused;  // 0x0d
    unsigned int m_start;    // 0x10, milliseconds
    unsigned int m_position; // 0x14, where Resume goes on
    unsigned int m_end;      // 0x18
    int m_repeat;            // 0x1c, 1 = the track, 2 = the whole CD
    int m_track;             // 0x20
};

extern Redbook g_redbook; // 0x471b60

#endif
