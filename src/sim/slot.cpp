#include "sim/slot.h"
#include "sim/view.h"

// FUNCTION: RCRACERS 0x004230b0
View* Slot::GetData()
{
    return &g_views.m_views[m_index];
}
