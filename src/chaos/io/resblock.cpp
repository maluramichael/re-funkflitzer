#include "chaos/common.h"
#include "chaos/io/resblock.h"

#include <stdio.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\io\\RESBLOCK.CPP"

// GLOBAL: RCRACERS 0x010f4ff4
int g_lastResourceSize;

// FUNCTION: RCRACERS 0x00451300
ResBlock::ResBlock()
{
    m_isOpen = 0;
    m_count = 0;
    m_entries = 0;
    m_mapping = 0;
    m_data = 0;
}

// FUNCTION: RCRACERS 0x00451320
ResBlock::~ResBlock()
{
    Close();
}

// FUNCTION: RCRACERS 0x00451370
bool ResBlock::Load(const char* p_path)
{
    Close();

    if (m_file.Open(p_path, 0)) {
        int magic;
        m_file.Read(&magic, sizeof(magic));
        m_file.Read(&m_count, sizeof(m_count));

        if (magic != 0xba99a9e) {
            Assert(SOURCE_FILE, 53, p_path, 1);
        }

        m_entries = new ResEntry[m_count];
        m_file.Read(m_entries, m_count * sizeof(ResEntry));
        m_isOpen = 1;
        Map();
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00451410
bool ResBlock::Open(const char* p_name, const char** p_paths)
{
    char path[260];

    for (int i = 0; p_paths[i]; i++) {
        sprintf(path, "%s%s", p_paths[i], p_name);

        if (Load(path)) {
            return 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00451480
const char* FindPath(const char* p_name, const char** p_paths)
{
    char path[260];

    for (int i = 0; p_paths[i]; i++) {
        sprintf(path, "%s%s", p_paths[i], p_name);

        if (FileExists(path)) {
            return p_paths[i];
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004514f0
void ResBlock::Close()
{
    if (m_isOpen) {
        Unmap();

        if (m_file.m_open) {
            m_file.Close();
        }

        if (m_entries) {
            delete m_entries;
        }

        m_isOpen = 0;
        m_count = 0;
        m_entries = 0;
    }
}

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
