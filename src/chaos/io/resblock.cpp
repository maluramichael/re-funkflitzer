#include "chaos/common.h"
#include "chaos/io/resblock.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>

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

// FUNCTION: RCRACERS 0x00451530
int ResBlock::FindIndex(const char* p_name)
{
    int result = -1;

    if (m_isOpen && (int) strlen(p_name) <= 12) {
        char name[13];
        memset(name, 0, sizeof(name));
        strcpy(name, p_name);
        _strupr(name);

        int low = 0;
        int high = m_count - 1;

        while (result == -1) {
            if (low > high) {
                break;
            }

            int middle = (low + high) >> 1;
            int order = memcmp(m_entries[middle].m_name, name, 12);

            if (order < 0) {
                low = middle + 1;
            } else if (order > 0) {
                high = middle - 1;
            } else {
                result = middle;
            }
        }
    }

    return result;
}

// FUNCTION: RCRACERS 0x00451610
bool ResBlock::Map()
{
    Unmap();

    DWORD sizeHigh;
    HANDLE file = m_file.m_handle;
    DWORD size = GetFileSize(file, &sizeHigh);
    m_mapping = CreateFileMappingA(file, NULL, PAGE_READONLY, 0, size, NULL);

    if (!m_mapping) {
        Assert(SOURCE_FILE, 184, "createMap: CreateFileMapping", 1);
    }

    m_data = (char*) MapViewOfFile(m_mapping, FILE_MAP_READ, 0, 0, 0);

    if (!m_data) {
        Assert(SOURCE_FILE, 194, "createMap: MapViewOfFile", 1);
    }

    return 1;
}

// FUNCTION: RCRACERS 0x00451690
void ResBlock::Unmap()
{
    if (m_data) {
        UnmapViewOfFile(m_data);
    }

    if (m_mapping) {
        CloseHandle(m_mapping);
    }

    m_mapping = 0;
    m_data = 0;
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

// FUNCTION: RCRACERS 0x00451730
bool ResBlock::OpenFile(const char* p_name, File* p_file)
{
    int index = FindIndex(p_name);

    if (index != -1) {
        int size;
        m_file.Seek(m_entries[index].m_offset, FILE_BEGIN);
        m_file.Read(&size, sizeof(size));
        *p_file = m_file;
        p_file->SetRange(0, m_entries[index].m_offset + sizeof(size), size);
        p_file->Seek(0, FILE_BEGIN);
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004517b0
void* ReadWholeFile(File* p_file, void* p_buffer, unsigned int p_capacity)
{
    void* result = 0;
    unsigned int size = p_file->GetSize();
    g_lastResourceSize = size;

    if (size) {
        if (!p_buffer) {
            p_buffer = new char[size];

            if (!p_buffer) {
                p_buffer = new char[size];
            }
        } else if (size > p_capacity) {
            Assert(SOURCE_FILE, 288, "Invalid data", 1);
        }

        if (p_buffer) {
            p_file->Read(p_buffer, size);
            result = p_buffer;
        }
    }

    return result;
}

// FUNCTION: RCRACERS 0x00451830
void* ResBlock::Read(const char* p_name, unsigned char p_required, void* p_buffer, unsigned int p_capacity)
{
    void* result = 0;
    File file;

    if (OpenFile(p_name, &file)) {
        result = ReadWholeFile(&file, p_buffer, p_capacity);
        file.Close();

        if (!result && p_required) {
            Assert(SOURCE_FILE, 317, "Out of memory", 1);
        }
    } else if (p_required) {
        Assert(SOURCE_FILE, 320, Format("Missing file: %s", p_name), 1);
    }

    return result;
}
