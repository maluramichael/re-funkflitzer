#ifndef RESOURCE_H
#define RESOURCE_H

#include "chaos/io/resblock.h"

// The open resource sources (directories and resource blocks), searched in order. SIZE 0x238
class Resources {
public:
    Resources();
    ~Resources();
    bool Open(const char** p_names, const char** p_paths);
    void Close();
    bool OpenFile(const char* p_name, File* p_file);
    void* Load(const char* p_name, unsigned char p_required, void* p_buffer, unsigned int p_capacity);
    void* Find(const char* p_name, unsigned char p_required);
    void Release(void* p_data); // 0x43a930, empty

    int m_count;               // 0x00
    int m_types[10];           // 0x04, 1 = directory, 2 = resource block
    const char* m_names[10];   // 0x2c
    ResBlock m_blocks[10];     // 0x54
    unsigned char m_isOpen;    // 0x234
};

// free what Resources::Load allocated; FreeResource is taken by windows.h
void FreeLoaded(void* p_data);

extern Resources g_resources;

#endif
