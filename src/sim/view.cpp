// the views of the players
#include "sim/race.h"
#include "sim/view.h"

#include <stdlib.h>
#include <string.h>

// GLOBAL: RCRACERS 0x010d2b28
ViewList g_views;

// FUNCTION: RCRACERS 0x004164e0
Vehicle* View::GetVehicle()
{
    return &g_vehicles.m_vehicles[m_vehicle];
}

// FUNCTION: RCRACERS 0x00416500
void ViewList::Reset()
{
    for (unsigned int i = 0; i < m_count; i++) {
        View* view = &m_views[i];
        view->m_unk0x1c = 0;
        view->m_unk0x20 = 0;
        view->m_flags &= ~1;
        view->m_unk0x24 = 0;
    }
}

// FUNCTION: RCRACERS 0x00416540
void ViewList::Clear()
{
    for (unsigned int i = 0; i < m_count; i++) {
        if (m_views[i].m_name) {
            free(m_views[i].m_name);
            m_views[i].m_name = 0;
        }
    }

    m_count = 0;
}

// FUNCTION: RCRACERS 0x004165a0
View* ViewList::Add(const char* p_name, int p_unk0x10, int p_unk0x14, int p_unk0x18)
{
    if (m_count < 4) {
        View* view = &m_views[m_count++];

        memset(view, 0, sizeof(View));
        view->m_number = view->m_vehicle = view - m_views;
        view->m_name = strdup(p_name);
        view->m_unk0x10 = p_unk0x10;
        view->m_unk0x14 = p_unk0x14;
        view->m_unk0x18 = p_unk0x18;
        return view;
    }

    return 0;
}
