#ifndef DIRTY_H
#define DIRTY_H

// like Rect, but without a constructor: the list below has no static initializer
struct DirtyCorner {
    int x;
    int y;
};

// two corners, not four values: the original copies the far one as a whole
struct DirtyRect {
    DirtyCorner min;
    DirtyCorner max;
};

// copy p_rect from the backdrop into the frame and remember it
void RestoreDirtyRect(const DirtyRect* p_rect);

void ResetDirtyRects();

extern int g_dirtyCount;

#endif
