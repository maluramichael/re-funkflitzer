#include "chaos/misc/simbase.h"
#include "chaos/common.h"

#include <string.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\misc\\simbase.cpp"

// FUNCTION: RCRACERS 0x00450240
SimGroup::SimGroup()
{
    Clear();
}

// FUNCTION: RCRACERS 0x00450260
void SimGroup::Clear()
{
    memset(m_objects, 0, sizeof(m_objects));
    m_count = 0;
}

// FUNCTION: RCRACERS 0x00450280
void SimGroup::Add(SimObject* p_object)
{
    if (p_object) {
        for (int i = 0; i < m_count; i++) {
            if (m_objects[i] == p_object) {
                return;
            }
        }

        if (m_count >= 8) {
            Assert(SOURCE_FILE, 44, "", 1);
        }

        m_objects[m_count] = p_object;
        m_count++;
    }
}

// FUNCTION: RCRACERS 0x004502e0
void SimGroup::Remove(SimObject* p_object)
{
    if (p_object) {
        int i = 0;
        int count = 0;

        for (; i < m_count; i++) {
            if (m_objects[i] != p_object) {
                m_objects[count++] = m_objects[i];
            }
        }

        m_count = count;

        for (int j = count; j < 8; j++) {
            m_objects[j] = 0;
        }
    }
}

// FUNCTION: RCRACERS 0x00450340
bool SimGroup::OnMessage(const Message& p_message)
{
    for (SimObject** object = m_objects; object != m_objects + m_count; object++) {
        if ((*object)->OnMessage(p_message)) {
            return 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00450380
bool SimGroup::Unk0x04(int p_unused)
{
    for (SimObject** object = m_objects; object != m_objects + m_count; object++) {
        if ((*object)->Unk0x04(p_unused)) {
            return 1;
        }
    }

    return 0;
}
