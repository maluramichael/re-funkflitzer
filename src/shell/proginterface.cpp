// loading of the pages and their controls
#include "shell/proginterface.h"

#include "chaos/graph/surface.h"
#include "chaos/misc/error.h"
#include "shell/dropbutton.h"
#include "shell/listbox.h"
#include "shell/myeditbutton.h"
#include "shell/radiobutton.h"
#include "shell/scrollbar.h"

void __cdecl Trace(const char* p_format, ...);                  // 0x4033d0, empty
int __fastcall GetDirectory(int p_drive, char* p_path);        // 0x440850
int __fastcall ChangeDirectory(const char* p_path);               // 0x4407b0
const char* __fastcall GetDirectoryOfPath(const char* p_path);  // 0x440820

extern WinBuffer* g_winBuffer; // 0x10dbec8, the first of the buffers

// FUNCTION: RCRACERS 0x004095f0
ProgInterface::~ProgInterface()
{
    if (m_ownsBuffer && m_buffer) {
        delete m_buffer;
    }
}

// FUNCTION: RCRACERS 0x00409750
ProgInterface* __fastcall LoadInterface(const char* p_path, int p_flags, ReleaseHandler p_onRelease)
{
    TBBuffer* buffer = (TBBuffer*) g_winBuffer;

    if (p_flags & 1) {
        p_flags |= 2;
    }

    ProgInterface* page = new ProgInterface;

    if (!page) {
        return 0;
    }

    char directory[300];
    GetDirectory(0, directory);
    ChangeDirectory(GetDirectoryOfPath(p_path));

    if (!page->Load(p_path, p_flags & 2)) {
        ChangeDirectory(directory);
        delete page;
        Trace("%s Interface Load Failed", p_path);
        return 0;
    }

    ChangeDirectory(directory);

    if (p_flags & 1) {
        int bits = g_winBuffer ? ((TBBuffer*) g_winBuffer)->m_bytesPerPixel << 3 : 8;
        buffer = (TBBuffer*) new TBWinBuffer(page->m_bounds.m_width, page->m_bounds.m_height, bits, 1);

        if (!buffer) {
            delete page;
            Trace("Interface Buffer Allocation Failed");
            return 0;
        }

        buffer->SetMode(0x10);
    }

    page->m_ownsBuffer = p_flags & 1;
    page->SetBuffer(buffer);
    buffer->SetBackColor(0);

    if (p_onRelease) {
        for (TBHotspot* control = FindControls(g_controlList, page->m_page, 0); control; control = control->m_nextFound) {
            control->m_onRelease = p_onRelease;
        }
    }

    return page;
}

// FUNCTION: RCRACERS 0x00409920
TBIButton* ProgInterface::CreateButton(int p_type, TBFile* p_file)
{
    switch (p_type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return TBInterface::CreateButton(p_type, p_file);
    case 0x40:
        return new RadioButton((TBIPage*) (void*) this, 0x40, p_file);
    case 7:
        return new DropButton((TBIPage*) (void*) this, 7, p_file);
    case 0x41:
        return new MyEditButton((TBIPage*) (void*) this, 0x41, p_file);
    case 0x42:
        return new MyStringListBox((TBIPage*) (void*) this, 0x42, p_file);
    case 0x43:
        return new MyScrollBar((TBIPage*) (void*) this, 0x43, p_file);
    default:
        Trace("ProgInterface::CreateButton()\nButton type %d is unsupported.", p_type);
        g_lastError = 0xb;
        break;
    }

    return 0;
}

// SYNTHETIC: RCRACERS 0x00409b40
// TBInterface::~TBInterface

const char* ProgInterface::GetButtonName(int p_type)
{
    return 0;
}

const char* ProgInterface::GetButtonDescription(int p_type)
{
    return 0;
}
