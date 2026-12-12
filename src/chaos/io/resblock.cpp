#include "chaos/common.h"
#include "chaos/io/resblock.h"

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\io\\RESBLOCK.CPP"

// GLOBAL: RCRACERS 0x010f4ff4
int g_lastResourceSize;

// FUNCTION: RCRACERS 0x004516c0
void* ResBlock::Find(const char* p_name, unsigned char p_required)
{
    void* result = 0;
    int index = FindIndex(p_name);

    if (index != -1) {
        int* data = (int*) (m_entries[index].m_offset + m_data);
        g_lastResourceSize = *data;
        result = (void*) (data + 1);
    } else if (p_required) {
        Assert(SOURCE_FILE, 229, Format("Missing file: %s", p_name), 1);
    }

    return result;
}
