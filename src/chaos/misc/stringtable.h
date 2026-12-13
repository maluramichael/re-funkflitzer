#ifndef STRINGTABLE_H
#define STRINGTABLE_H

// tables of numbered texts, out of a resource or a program library, names invented

#include "chaos/io/tbresource.h"

// SIZE 0x34
// VTABLE: RCRACERS 0x004636a4
class TBStringTable : public TBResource {
public:
    TBStringTable();
    virtual bool Release(); // 0x43cbe0

    TBStringTable* m_nextTable; // 0x18
    void* m_unk0x1c[2];         // 0x1c
    unsigned int m_firstId;     // 0x24
    unsigned int m_count;       // 0x28
    int m_unk0x2c;              // 0x2c
    void* m_module;             // 0x30, library with the texts
};

#endif
