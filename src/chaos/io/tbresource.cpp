// the list of everything that was loaded by its name, the names are in the name tables 0x5fc3
// (directories) and 0x5fc4 (files)
// NO-EH (the original has no unwind tables here)
#include "chaos/io/path.h"
#include "chaos/io/tbresource.h"
#include "chaos/misc/names.h"
#include "util/string.h"

void __cdecl Trace(const char* p_format, ...);          // 0x4033d0, empty
const char* __fastcall GetFileName(const char* p_path); // 0x43c880

// GLOBAL: RCRACERS 0x010dd1e4
TBResource* g_firstResource;

// GLOBAL: RCRACERS 0x010dd1e8
char g_resourcePath[300];

// FUNCTION: RCRACERS 0x0043ffb0
bool TBResource::Register(const char* p_name)
{
    if (!p_name) {
        return 0;
    }

    AddRef(1);

    TBResource* found = FindTBResource(p_name);

    if (!found || found != this) {
        const char* path = GetFullPath(0, p_name);
        m_directory = AddName(0x5fc3, 0, GetDirectoryOfPath(path));
        m_fileName = AddName(0x5fc4, 0, GetFileName(path));

        if (!FindResourceEntry(this)) {
            m_next = g_firstResource;
            g_firstResource = this;
        }
    }

    return 1;
}

// FUNCTION: RCRACERS 0x00440040
bool TBResource::Release()
{
    if (!AddRef(-1) && !m_unk0x0c) {
        TBResource* previous = 0;

        for (TBResource* current = g_firstResource; current != this;) {
            previous = current;
            current = current->m_next;

            if (!current) {
                Trace("TBResource::Remove()\nA invalid resource pointer is being used!");
            }
        }

        if (previous) {
            previous->m_next = m_next;
        }
        else {
            g_firstResource = m_next;
        }

        // the names stay while another resource uses them
        for (TBResource* other = g_firstResource; other && m_fileName && m_directory; other = other->m_next) {
            if (other->m_fileName == m_fileName) {
                m_fileName = 0;
            }

            if (other->m_directory == m_directory) {
                m_directory = 0;
            }
        }

        if (m_fileName) {
            RemoveName(0x5fc4, m_fileName, 0);
        }

        if (m_directory) {
            RemoveName(0x5fc3, m_directory, 0);
        }

        m_next = 0;
        m_fileName = 0;
        m_directory = 0;
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00440110
int TBResource::AddRef(int p_count)
{
    m_references += p_count;

    if (m_references < 0) {
        m_references = 0;
    }

    return m_references;
}

// FUNCTION: RCRACERS 0x00440130
const char* TBResource::GetPath()
{
    if (m_directory && m_fileName) {
        char* file = GetName(0x5fc4, m_fileName);
        CopyString(g_resourcePath, GetFullPath(GetName(0x5fc3, m_directory), file));
        return g_resourcePath;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00440180
TBResource* __fastcall FindTBResource(const char* p_name)
{
    const char* path = GetFullPath(0, p_name);
    unsigned int directory = FindNameId(0x5fc3, GetDirectoryOfPath(path));
    unsigned int file = FindNameId(0x5fc4, GetFileName(path));
    TBResource* resource;

    for (resource = g_firstResource; resource; resource = resource->m_next) {
        if (resource->m_directory == directory && resource->m_fileName == file) {
            break;
        }
    }

    return resource;
}

// FUNCTION: RCRACERS 0x004401e0
TBResource* __fastcall FindResourceEntry(TBResource* p_resource)
{
    TBResource* resource;

    for (resource = g_firstResource; resource; resource = resource->m_next) {
        if (resource == p_resource) {
            break;
        }
    }

    return resource;
}
