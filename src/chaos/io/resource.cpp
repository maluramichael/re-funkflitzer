#include "chaos/common.h"
#include "chaos/io/resblock.h"

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\io\\RESOURCE.CPP"

// GLOBAL: RCRACERS 0x010f4510
int g_resourceSize;

// The open resource blocks, searched in order
class Resources {
public:
    void* Find(const char* p_name, unsigned char p_required);

    int m_count;           // 0x00
    int m_types[20];       // 0x04, 2 = resource block
    ResBlock m_blocks[20]; // 0x54
};

// FUNCTION: RCRACERS 0x0044c7e0
void* Resources::Find(const char* p_name, unsigned char p_required)
{
    void* data = 0;
    int i = 0;

    while (!data && i < m_count) {
        if (m_types[i] == 2) {
            data = m_blocks[i].Find(p_name, 0);
        }

        i++;
    }

    if (!data) {
        if (p_required) {
            Assert(SOURCE_FILE, 285, Format("Missing file: %s", p_name), 1);
        }
    }

    g_resourceSize = g_lastResourceSize;
    return data;
}
