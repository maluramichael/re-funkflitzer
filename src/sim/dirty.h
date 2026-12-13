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
// p_unused is set to 1 by UpdateDirtyRect and never read
void RestoreDirtyRect(const DirtyRect* p_rect, unsigned char p_unused);

// RestoreDirtyRect for a model, the original keeps it as a function of its own
void UpdateDirtyRect(const DirtyRect* p_rect);

void ResetDirtyRects();

extern int g_dirtyCount;

// position of the view inside the backdrop, and the size of the backdrop
extern int g_scrollX;
extern int g_scrollY;
extern int g_backdropPitch;
extern int g_backdropHeight;

#endif
