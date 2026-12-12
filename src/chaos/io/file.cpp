#include "chaos/io/file.h"

#include <windows.h>

// GLOBAL: RCRACERS 0x010f4e98
int g_filesOpened;

// GLOBAL: RCRACERS 0x010f4e9c
int g_filesClosed;

// GLOBAL: RCRACERS 0x010f4ea0
int g_countedRanges;

// FUNCTION: RCRACERS 0x0044e020
File::File()
{
    m_open = 0;
    m_handle = 0;
    m_unk0x0c = 0;
}

// FUNCTION: RCRACERS 0x0044e030
File::~File()
{
    if (m_open) {
        Close();
    }
}

// FUNCTION: RCRACERS 0x0044e040
bool File::Open(const char* p_path, int p_mode)
{
    bool failed = 1;
    Close();

    if (p_path) {
        DWORD access = GENERIC_READ;
        DWORD creation = OPEN_EXISTING;

        if (p_mode & 1) {
            access = GENERIC_READ | GENERIC_WRITE;
        }

        if (p_mode & 2) {
            creation = OPEN_ALWAYS;
        }

        if (p_mode & 4) {
            creation = CREATE_ALWAYS;
        }

        m_handle = CreateFileA(p_path, access, FILE_SHARE_READ, NULL, creation, FILE_ATTRIBUTE_NORMAL, NULL);

        if (m_handle != INVALID_HANDLE_VALUE) {
            m_open = 1;
            failed = 0;
            g_filesOpened++;
        }
    }

    m_mode = p_mode;
    SetRange(0, 0, 0x7fffffff);
    return !failed;
}

// FUNCTION: RCRACERS 0x0044e0d0
bool File::Close()
{
    bool failed = 0;

    if (m_open) {
        if (!m_ranged) {
            failed = !CloseHandle(m_handle);
            g_filesClosed++;
        }

        if (m_counted) {
            g_countedRanges--;
        }

        m_open = 0;
        m_handle = 0;
    }

    return !failed;
}
