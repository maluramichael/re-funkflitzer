#ifndef RESBLOCK_H
#define RESBLOCK_H

#include "chaos/io/file.h"

// SIZE 0x10
struct ResEntry {
    char m_name[0x0c]; // upper case, padded with zeros; the entries are sorted by it
    int m_offset; // 0x0c, into the block's data
};

// One packed resource file (.rbx), SIZE 0x30
class ResBlock {
public:
    ResBlock();
    ~ResBlock();
    bool Open(const char* p_name, const char** p_paths); // tries every path
    bool Load(const char* p_path);
    void Close();
    bool Map();
    void Unmap();
    bool OpenFile(const char* p_name, File* p_file);
    int FindIndex(const char* p_name);
    void* Find(const char* p_name, unsigned char p_required);
    // a copy of the resource, in p_buffer or allocated
    void* Read(const char* p_name, unsigned char p_required, void* p_buffer, unsigned int p_capacity);

    unsigned char m_isOpen; // 0x00
    int m_count;            // 0x04
    ResEntry* m_entries;    // 0x08
    File m_file;            // 0x0c
    void* m_mapping;        // 0x28
    char* m_data;           // 0x2c, view of the whole file
};

// size of the resource returned by the last Find
extern int g_lastResourceSize;

// read the whole file into p_buffer, allocates one if p_buffer is 0
void* ReadWholeFile(File* p_file, void* p_buffer, unsigned int p_capacity);

// the first of p_paths that has the file, 0 if none
const char* FindPath(const char* p_name, const char** p_paths);

#endif
