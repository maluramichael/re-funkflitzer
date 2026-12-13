#ifndef SLOT_H
#define SLOT_H

struct View;

// base of the things that belong to one player
class Slot {
public:
    View* GetData();

    int m_index; // 0x00
};

#endif
