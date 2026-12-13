#ifndef DIRTYLIST_H
#define DIRTYLIST_H

class TBRect;

// one area that still has to be copied, SIZE 0x1c
struct DirtyRect {
    DirtyRect* m_next; // 0x00, also in the list of the free ones
    int m_area;        // 0x04
    int m_unk0x08;     // 0x08, 2 for the first one of a block
    int m_left;        // 0x0c
    int m_top;         // 0x10
    int m_right;       // 0x14
    int m_bottom;      // 0x18
};

// the areas of a buffer that still have to be copied, TBDirty in the messages; SIZE 0x1c.
// Show (0x43f460) and Clear (0x43f590) are declared with UpdateList (shell/updates.h)
struct DirtyList {
    // p_line goes from x/y to width/height, long lines are split
    void AddLine(const TBRect* p_line, const TBRect* p_clip);                    // 0x43f2b0
    void Add(int p_x, int p_y, int p_width, int p_height, const TBRect* p_clip); // 0x43ef40

    DirtyRect* m_first; // 0x00
    int m_area;         // 0x04
    int m_flags;        // 0x08, 4 = frame them, 8 = join, 0x10 = cut off overlaps, 0x20 = off
    int m_left;         // 0x0c, around all of them
    int m_top;          // 0x10
    int m_right;        // 0x14
    int m_bottom;       // 0x18
};

// adds p_count rectangles to the free ones, returns how many there are in all
int __fastcall AllocateDirtyRects(int p_count); // 0x43eed0

#endif
