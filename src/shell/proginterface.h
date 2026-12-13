#ifndef SHELL_PROGINTERFACE_H
#define SHELL_PROGINTERFACE_H

#include <string.h>

#include "chaos/graph/tbbuffer.h"
#include "chaos/io/bfile.h"

// a page of controls loaded from a .tbi file, names of the classes from the RTTI, other names invented.
// menus/widgets.h only declares it as far as the menus need it.

// SIZE 0x24
// VTABLE: RCRACERS 0x00462c18
class TBInterface {
public:
    TBInterface();             // 0x440200
    ~TBInterface() { Clear(); }

    virtual TBIButton* CreateButton(int p_type, TBFile* p_file); // vtable+0x00, 0x440230
    virtual const char* GetButtonName(int p_type);               // vtable+0x04, 0x440330
    virtual const char* GetButtonDescription(int p_type);        // vtable+0x08, 0x4403a0

    int Load(const char* p_path, int p_flags); // 0x440410
    void SetBuffer(TBBuffer* p_buffer);        // 0x440750
    void Clear();                              // 0x4406f0

    int m_page;          // 0x04
    int m_unk0x08;       // 0x08
    TBBuffer* m_buffer;  // 0x0c
    void* m_pictures;    // 0x10
    TBRect m_bounds;     // 0x14
};

// the pages of the game with its own controls; SIZE 0x28
// VTABLE: RCRACERS 0x00462c28
class ProgInterface : public TBInterface {
public:
    ProgInterface() { memset(&m_ownsBuffer, 0, sizeof(int)); }
    ~ProgInterface(); // 0x4095f0

    virtual TBIButton* CreateButton(int p_type, TBFile* p_file);
    virtual const char* GetButtonName(int p_type);
    virtual const char* GetButtonDescription(int p_type);

    unsigned char m_ownsBuffer; // 0x24, delete m_buffer with the page
};



typedef void(__fastcall* ReleaseHandler)(int p_id, int p_flags);

// p_flags: 1 = with its own buffer, 2 is passed on to the loader
ProgInterface* __fastcall LoadInterface(const char* p_path, int p_flags, ReleaseHandler p_onRelease); // 0x409750

#endif
