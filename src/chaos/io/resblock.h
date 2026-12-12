#ifndef RESBLOCK_H
#define RESBLOCK_H

#include "chaos/io/file.h"

// SIZE 0x10
struct ResEntry {
    char m_unk0x00[0x0c];
    int m_offset; // 0x0c, into the block's data
};

// One packed resource file (.rbx), SIZE 0x30
class ResBlock {
public:
    ResBlock();
    ~ResBlock();
    bool Open(const char* p_name, const char** p_paths);
    void Close();
    bool OpenFile(const char* p_name, File* p_file);
    int FindIndex(const char* p_name);
    void* Find(const char* p_name, unsigned char p_required);

    char m_unk0x00[0x08];
    ResEntry* m_entries; // 0x08
    char m_unk0x0c[0x20];
    char* m_data; // 0x2c
};

// size of the resource returned by the last Find
extern int g_lastResourceSize;

// read the whole file into p_buffer, allocates one if p_buffer is 0
void* ReadWholeFile(File* p_file, void* p_buffer, unsigned int p_capacity);

#endif
