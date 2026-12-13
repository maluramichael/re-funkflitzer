#include "chaos/io/resource.h"
#include "chaos/common.h"

#include <string.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\chaos\\io\\RESOURCE.CPP"

// GLOBAL: RCRACERS 0x010f4510
int g_resourceSize;

// What VC6 generates for this global: run the constructor, register the destructor, the destructor call.
// SYNTHETIC: RCRACERS 0x0044c430
// $E4

// SYNTHETIC: RCRACERS 0x0044c440
// $E1

// SYNTHETIC: RCRACERS 0x0044c450
// $E3

// SYNTHETIC: RCRACERS 0x0044c460
// $E2

// GLOBAL: RCRACERS 0x010f42d8
Resources g_resources;

// FUNCTION: RCRACERS 0x0044c470
Resources::Resources()
{
    m_isOpen = 0;
    m_count = 0;
}

// FUNCTION: RCRACERS 0x0044c4a0
Resources::~Resources()
{
    Close();
}

// FUNCTION: RCRACERS 0x0044c500
bool Resources::Open(const char** p_names, const char** p_paths)
{
    if (!this || m_isOpen) {
        Assert(SOURCE_FILE, 72, "", 1);
    }

    m_count = 0;

    for (int i = 0; i < 10; i++) {
        if (!p_names[i]) {
            break;
        }

        m_names[m_count] = p_names[i];
        m_types[m_count] = 1;

        if (strchr(p_names[i], '.')) {
            m_types[m_count] = 2;

            if (!m_blocks[m_count].Open(p_names[i], p_paths)) {
                continue;
            }
        }

        m_count++;
    }

    m_isOpen = 1;
    return 1;
}

// FUNCTION: RCRACERS 0x0044c5a0
void Resources::Close()
{
    if (m_isOpen) {
        for (int i = 0; i < m_count; i++) {
            if (m_types[i] == 2) {
                m_blocks[i].Close();
            }
        }

        m_isOpen = 0;
        m_count = 0;
    }
}

// FUNCTION: RCRACERS 0x0044c5f0
bool Resources::OpenFile(const char* p_name, File* p_file)
{
    char path[260];

    for (int i = 0; i < m_count; i++) {
        if (m_types[i] == 1) {
            strcpy(path, m_names[i]);
            strcat(path, p_name);

            if (p_file->Open(path, 0)) {
                return 1;
            }
        } else if (m_types[i] == 2) {
            if (m_blocks[i].OpenFile(p_name, p_file)) {
                return 1;
            }
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044c6f0
void* Resources::Load(const char* p_name, unsigned char p_required, void* p_buffer, unsigned int p_capacity)
{
    void* data = 0;
    File file;

    if (OpenFile(p_name, &file)) {
        data = ReadWholeFile(&file, p_buffer, p_capacity);
        g_resourceSize = g_lastResourceSize;
        file.Close();

        if (!data && p_required) {
            Assert(SOURCE_FILE, 247, "Out of memory", 1);
        }
    } else if (p_required) {
        Assert(SOURCE_FILE, 250, Format("Missing file: %s", p_name), 1);
    }

    return data;
}

// FUNCTION: RCRACERS 0x0044c7d0
void FreeLoaded(void* p_data)
{
    if (p_data) {
        delete p_data;
    }
}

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
