#include "chaos/io/file.h"

#include <stdio.h>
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
    m_errors = 0;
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

// FUNCTION: RCRACERS 0x0044e120
int File::GetSize()
{
    if (m_open) {
        if (m_ranged) {
            return m_length;
        }

        int position = Seek(0, FILE_CURRENT);
        int size = Seek(0, FILE_END);
        Seek(position, FILE_BEGIN);
        return size;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044e170
int File::Read(void* p_buffer, int p_length)
{
    DWORD read = 0;

    if (m_open && p_buffer) {
        bool failed = !ReadFile(m_handle, p_buffer, p_length, &read, NULL);
        CountError(failed | (p_length != read));
    }

    return read;
}

// FUNCTION: RCRACERS 0x0044e1c0
int File::Write(const void* p_buffer, int p_length)
{
    DWORD written = (DWORD) -1;

    if (m_open && p_buffer && (m_mode & 1) && !m_ranged) {
        bool failed = !WriteFile(m_handle, p_buffer, p_length, &written, NULL);
        CountError(failed | (p_length != written));
    }

    return written;
}

// FUNCTION: RCRACERS 0x0044e220
int File::Seek(int p_offset, int p_origin)
{
    int result = -1;
    bool failed = 0;

    if (m_ranged) {
        if (p_origin == FILE_BEGIN) {
            p_offset += m_start;
        }
        else if (p_origin == FILE_END) {
            p_offset = m_length + m_start - p_offset;
        }
    }
    int offset = p_offset;

    if (m_open && p_origin >= FILE_BEGIN && p_origin <= FILE_END) {
        result = SetFilePointer(m_handle, offset, NULL, p_origin);
        failed = result == -1;
    }
    CountError(failed);

    return result;
}

// FUNCTION: RCRACERS 0x0044e290
int File::TakeErrors()
{
    int errors = m_errors;
    m_errors = 0;
    return errors;
}

// FUNCTION: RCRACERS 0x0044e2a0
void File::SetRange(int p_counted, int p_start, int p_length)
{
    m_start = p_start;
    m_length = p_length;
    m_ranged = p_start || p_length != 0x7fffffff;
    m_counted = m_ranged && p_counted;
    g_countedRanges += m_counted;
}

// FUNCTION: RCRACERS 0x0044e2f0
bool FileExists(const char* p_path)
{
    bool failed = 1;

    if (p_path) {
        failed = GetFileAttributesA(p_path) == 0xffffffff;
    }

    return !failed;
}

// FUNCTION: RCRACERS 0x0044e310
bool RemoveFile(const char* p_path)
{
    bool failed = 1;

    if (p_path) {
        failed = !DeleteFileA(p_path);
    }

    return !failed;
}

// FUNCTION: RCRACERS 0x0044e330
int DiskFreeSpace(char p_drive)
{
    int result = -1;
    char root[16];
    DWORD sectors;
    DWORD bytes;
    DWORD freeClusters;
    DWORD totalClusters;

    sprintf(root, "%c:\\", p_drive);

    if (GetDiskFreeSpaceA(p_drive ? root : NULL, &sectors, &bytes, &freeClusters, &totalClusters)) {
        DWORD cluster = sectors * bytes;
        result = cluster * freeClusters;

        if (result < 0 || (DWORD) cluster > (DWORD) result) {
            result = 0x7fffffff;
        }
    }

    return result;
}
