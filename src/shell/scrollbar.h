#ifndef SHELL_SCROLLBAR_H
#define SHELL_SCROLLBAR_H

#include "shell/controls.h"

// more of TBFrameList (shell/controls.h), name invented
class TBFrameMarkers : public TBFrameList {
public:
    int GetMarker(int p_frame); // 0x43e170, != 0 = a new group of frames starts
};

// a scroll bar, name from the RTTI of the original, member names invented; SIZE 0xc0
// VTABLE: RCRACERS 0x00462bdc
class MyScrollBar : public TBIButton {
public:
    MyScrollBar(TBIPage* p_page, int p_type, TBFile* p_file); // 0x408730

    virtual void Draw();
    virtual unsigned int OnInput(unsigned int p_input);
    virtual void OnRelease(int p_flags);
    virtual void Measure(int p_frame, TBRect* p_rect);
    virtual bool Save(TBFile* p_file);

    // pointer and buttons on one of the three parts, *p_current is the frame it shows
    int HandlePart(int p_frame, int p_count, TBRect* p_rect, int* p_current); // 0x4088e0
    void Update();                                                             // 0x4095c0

    int m_target;          // 0x70, control that shows what is scrolled
    float m_thumbPosition; // 0x74, pixels from the start of the track
    int m_measuredFrame;   // 0x78, first frame the parts were measured with
    int m_style;           // 0x7c, 1 = measured, 2 = horizontal, 0x10 = no buttons
    int m_dragOrigin;      // 0x80
    int m_repeatDelay;     // 0x84
    int m_step;            // 0x88, one press of a button
    DWORD m_pressTime;     // 0x8c
    unsigned int m_repeatTime; // 0x90, 0 = the press is new
    int m_travel;          // 0x94, pixels the thumb can move
    int m_thumbInset;      // 0x98, position of the thumb picture in the track
    int m_pressed;         // 0x9c, first frame of the held part, -1 = none
    int m_upFrame;         // 0xa0
    int m_downFrame;       // 0xa4
    int m_thumbFrame;      // 0xa8
    int m_trackFrame;      // 0xac
    int m_min;             // 0xb0
    int m_max;             // 0xb4
    int m_pageStep;        // 0xb8, one press beside the thumb
    int m_value;           // 0xbc
};

// the scroll bar p_id of the loaded page
int __fastcall SetScrollBarRange(int p_id, int p_min, int p_max, int p_pageStep); // 0x4087d0
int __fastcall GetScrollBarValue(int p_id);                                       // 0x408830, -1 = there is none
int __fastcall SetScrollBarValue(int p_id, int p_value);                          // 0x408870
int __fastcall SetScrollBarTarget(int p_id, int p_target);                        // 0x409570

#endif
