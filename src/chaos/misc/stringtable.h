#ifndef STRINGTABLE_H
#define STRINGTABLE_H

// tables of numbered texts, out of a resource or a program library, names invented

#include "chaos/io/tbresource.h"

// SIZE 0x34
// VTABLE: RCRACERS 0x004636a4
class TBStringTable : public TBResource {
public:
    TBStringTable(); // 0x43c8e0, links it into g_stringTables
    ~TBStringTable();
    virtual bool Release(); // 0x43cbe0

    TBStringTable* m_nextTable; // 0x18
    char* m_buffer;             // 0x1c, the file, every line ends with 0
    char** m_strings;           // 0x20, the lines
    unsigned int m_firstId;     // 0x24
    unsigned int m_count;       // 0x28
    unsigned int m_flags;       // 0x2c, 1 = keep backslashes
    void* m_module;             // 0x30, library with the texts
};

#endif
