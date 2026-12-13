#ifndef TBANIM_H
#define TBANIM_H

#include "chaos/graph/bmtable.h"
#include "chaos/io/tbresource.h"
#include "shell/controls.h"

// one frame of an animation, SIZE 0x0c
struct AnimFrame {
    short m_x;
    short m_y;
    short m_width;              // 0x04
    short m_height;             // 0x06
    unsigned short* m_commands; // 0x08, what draws it
};

// where the frames of a sequence start, the last one has no id
struct AnimSequence {
    unsigned short m_start;
    unsigned short m_id;
};

// an animation (ANM: chunk) with its bitmap tables, name from the RTTI of the original, members
// invented; SIZE 0x50. The buttons know it as TBFrameList (shell/controls.h).
// VTABLE: RCRACERS 0x004636c4
class TBAnim : public TBResource {
public:
    TBAnim(); // 0x43daf0

    virtual bool Release();                                                          // vtable+0x00
    virtual void DrawImage(const TableImage* p_image, int p_x, int p_y, int p_flags); // vtable+0x04
    virtual void DrawScaled(const TableImage* p_image, int p_x, int p_y, int p_width, int p_height,
                            int p_flags);                                            // vtable+0x08
    virtual void DrawRect(TBRect* p_rect);                                           // vtable+0x0c
    virtual void DrawLine(const TBRect* p_line);                                     // vtable+0x10
    virtual int PlaySound(int p_id, int p_priority, int p_flags, int p_pan, int p_volume,
                          int p_frequency);                                          // vtable+0x14
    virtual void StopSound(int p_id);                                                // vtable+0x18

    bool Draw(unsigned int p_frame, int p_x, int p_y, int p_flags); // 0x43e090, flags 1 and 2 mirror
    int GetSequenceStart(int p_id);                                 // 0x43e1b0, -1 = the end
    int GetSequenceLength(int p_id);                                // 0x43e200
    void DrawFrame(AnimFrame* p_frame, int p_x, int p_y, int p_flags); // 0x43e3c0

    char* m_buffer;                // 0x18, everything below in one block
    unsigned short* m_remap;       // 0x1c, 0 = none
    AnimFrame* m_frames;           // 0x20
    AnimSequence* m_sequences;     // 0x24
    unsigned int m_count;          // 0x28, frames
    int m_width;                   // 0x2c
    int m_height;                  // 0x30
    int m_sequenceCount;           // 0x34
    int m_tableCount;              // 0x38
    TBBitmapTable** m_tables;      // 0x3c, 1-based
    int m_xDivisor;                // 0x40, scale
    int m_xFactor;                 // 0x44
    int m_yDivisor;                // 0x48
    int m_yFactor;                 // 0x4c
};

TBAnim* __fastcall LoadAnim(const char* p_path, TBAnim* p_anim); // 0x43db20

#endif
