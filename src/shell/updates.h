#ifndef SHELL_UPDATES_H
#define SHELL_UPDATES_H

#include "chaos/graph/surface.h"
#include "chaos/gui/button.h"

// more methods of UpdateList (chaos/graph/surface.h), not rebuilt yet, names invented
struct PendingUpdates : public UpdateList {
    void Show(void* p_buffer);                                              // 0x43f460
};

#endif
