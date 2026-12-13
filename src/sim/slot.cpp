#include "sim/view.h"

class Slot {
public:
    View* GetData();

    int m_index; // 0x00
};

// FUNCTION: RCRACERS 0x004230b0
View* Slot::GetData()
{
    return &g_views.m_views[m_index];
}
