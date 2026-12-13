#ifndef SHELL_UPDATES_H
#define SHELL_UPDATES_H

#include "chaos/graph/surface.h"
#include "chaos/gui/button.h"

// more methods of UpdateList (chaos/graph/surface.h), not rebuilt yet, names invented
struct PendingUpdates : public UpdateList {
    void Add(int p_x, int p_y, int p_width, int p_height, TBRect* p_clip); // 0x43ef40
    void Show(void* p_buffer);                                              // 0x43f460
};

#endif
