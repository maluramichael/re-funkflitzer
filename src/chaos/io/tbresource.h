#ifndef TBRESOURCE_H
#define TBRESOURCE_H

#include <string.h>

// base of everything the library finds by its name, class name from the RTTI, methods invented; SIZE 0x18
// VTABLE: RCRACERS 0x00463624
class TBResource {
public:
    TBResource() { memset(&m_next, 0, 0x14); }
    ~TBResource() {}
    virtual bool Release(); // 0x440040, false while references are left

    int AddRef(int p_count);           // 0x440110, returns the new count
    bool Register(const char* p_name); // 0x43ffb0
    const char* GetPath();             // 0x440130, 0 = has no name

    TBResource* m_next; // 0x04
    int m_references;   // 0x08
    int m_unk0x0c;
    unsigned int m_fileName;  // 0x10, in the name table 0x5fc4
    unsigned int m_directory; // 0x14, in the name table 0x5fc3
};

TBResource* __fastcall FindTBResource(const char* p_name); // 0x440180
// p_resource if it is in the list, else 0
TBResource* __fastcall FindResourceEntry(TBResource* p_resource); // 0x4401e0

#endif
