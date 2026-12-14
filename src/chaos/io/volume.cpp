// volumes and the streams that read from them
// NO-EH (the original has no unwind tables here)
#include <windows.h>
#include <string.h>

#include "chaos/io/bfile.h"
#include "chaos/io/volume.h"
#include "chaos/misc/memory.h"
#include "util/string.h"

char* __fastcall FindChar(const char* p_text, char p_char);       // 0x43c770
char* __fastcall FindCharNoCase(const char* p_text, char p_char); // 0x43c7a0
char* __fastcall FindLast(const char* p_text, char p_char);       // 0x43c800
const char* __fastcall GetFileName(const char* p_path);           // 0x43c880
char* __fastcall GetFullPath(const char* p_directory, const char* p_path); // 0x4408c0
bool __fastcall FileExists(const char* p_path, unsigned char p_diskOnly); // 0x43bc00
const char* __fastcall FindVolumeFile(const char* p_name);               // 0x43bcf0

extern HINSTANCE g_instance; // 0x10dca10

// GLOBAL: RCRACERS 0x010dca20
CRITICAL_SECTION g_volumeLock;

// GLOBAL: RCRACERS 0x010dca38
char g_volumePath[300];

// GLOBAL: RCRACERS 0x010dcb68
TBVolume* g_volumes;

// GLOBAL: RCRACERS 0x010dcb6c
char g_programDirectory[300];

// lock of the volume list, empties the list when the program ends
class TBVolumeSystem {
public:
    TBVolumeSystem() { InitializeCriticalSection(&g_volumeLock); }
    ~TBVolumeSystem();
};

// SYNTHETIC: RCRACERS 0x0043ae30
// $E4

// SYNTHETIC: RCRACERS 0x0043ae40
// $E1

// SYNTHETIC: RCRACERS 0x0043ae50
// $E3

// SYNTHETIC: RCRACERS 0x0043ae60
// $E2

// GLOBAL: RCRACERS 0x010dcb64
TBVolumeSystem g_volumeSystem;

// FUNCTION: RCRACERS 0x0043ae70
TBVolumeSystem::~TBVolumeSystem()
{
    while (g_volumes) {
        RemoveVolumes(g_volumes->m_priority);
    }
    DeleteCriticalSection(&g_volumeLock);
}

// FUNCTION: RCRACERS 0x0043aea0
TBVolume::TBVolume(int p_priority)
{
    memset(&m_priority, 0, sizeof(TBVolume) - sizeof(TBVolume*));
    m_priority = p_priority;
    Insert();
}

// FUNCTION: RCRACERS 0x0043aed0
TBVolume::~TBVolume()
{
    FreeMemory(m_entries);
    Remove();
    if (m_file) {
        fclose(m_file);
    }
}

// FUNCTION: RCRACERS 0x0043af00
void TBVolume::Insert()
{
    TBVolume* previous = 0;

    for (TBVolume* volume = g_volumes; volume; volume = volume->m_next) {
        if (volume->m_priority <= m_priority) {
            break;
        }
        previous = volume;
    }

    if (previous) {
        m_next = previous->m_next;
        previous->m_next = this;
    }
    else {
        m_next = g_volumes;
        g_volumes = this;
    }
}

// FUNCTION: RCRACERS 0x0043af40
void TBVolume::Remove()
{
    if (this == g_volumes) {
        g_volumes = m_next;
        return;
    }

    TBVolume* volume;
    for (volume = g_volumes; volume; volume = volume->m_next) {
        if (volume->m_next == this) {
            break;
        }
    }

    if (volume) {
        volume->m_next = m_next;
    }
}

// FUNCTION: RCRACERS 0x0043af70
bool __fastcall AddVolume(const char* p_path, int p_priority)
{
    if (!p_path) {
        return 0;
    }

    const char* path = GetFullPath(0, p_path);
    TBVolume* volume;

    for (volume = g_volumes; volume; volume = volume->m_next) {
        if (!CompareNoCase(path, volume->m_path)) {
            break;
        }
    }

    if (volume) {
        if (p_priority != volume->m_priority) {
            volume->m_priority = p_priority;
            volume->Remove();
            volume->Insert();
        }
        return 1;
    }

    if (FindLast(path, '.') && FindLast(path, '.')[1]) {
        FILE* file = fopen(path, "rb");
        if (!file) {
            return 0;
        }

        char magic[12];
        short version;
        fread(magic, 9, 1, file);
        fread(&version, 2, 1, file);

        if (!CompareNoCase(magic, "TBVolume") && version <= 2000) {
            EnterCriticalSection(&g_volumeLock);
            volume = new TBVolume(p_priority);

            if (!volume) {
                fclose(file);
                LeaveCriticalSection(&g_volumeLock);
                return 0;
            }

            CopyString(volume->m_path, path);
            volume->m_version = version;
            volume->m_file = file;
            fread(&volume->m_count, 2, 1, file);
            fread(volume->m_order, 4, 1, file);
            fread(volume->m_key, 0x18, 1, file);
            volume->m_entries = (TBVolumeEntry*) AllocMemory(volume->m_count * sizeof(TBVolumeEntry), 0);

            if (volume->m_entries && fread(volume->m_entries, volume->m_count * sizeof(TBVolumeEntry), 1, file)) {
                LeaveCriticalSection(&g_volumeLock);
                return 1;
            }

            LeaveCriticalSection(&g_volumeLock);
            delete volume;
            return 0;
        }

        fclose(file);
        return 0;
    }

    EnterCriticalSection(&g_volumeLock);
    volume = new TBVolume(p_priority);
    if (volume) {
        CopyString(volume->m_path, path);
    }
    LeaveCriticalSection(&g_volumeLock);
    return volume != 0;
}

// FUNCTION: RCRACERS 0x0043b1c0
int __fastcall RemoveVolumes(int p_priority)
{
    int count = 0;

    EnterCriticalSection(&g_volumeLock);
    TBVolume* volume = g_volumes;
    while (volume) {
        TBVolume* next = volume->m_next;
        if (volume->m_priority == p_priority) {
            delete volume;
            count++;
        }
        volume = next;
    }
    LeaveCriticalSection(&g_volumeLock);

    return count;
}

// FUNCTION: RCRACERS 0x0043b220
int TBVolume::Hash(const char* p_name)
{
    if (!p_name) {
        return 0;
    }

    unsigned char name[0x18];
    memset(name, 0, sizeof(name));

    unsigned short sum, parity;
    unsigned char* out = name;
    unsigned char* key = m_key;
    sum = parity = 0;

    for (; *p_name && out < name + sizeof(name); p_name++) {
        *out = *p_name;
        if (*out >= 'a' && *out <= 'z') {
            *out ^= 0x20;
        }

        sum += *key++ * *out;
        parity ^= *out;

        if (*out == '\\' || *out == ':' || *out == '|') {
            memset(name, 0, sizeof(name));
            parity = 0;
            sum = 0;
            out = name;
            key = m_key;
        }
        else {
            out++;
        }
    }

    int hash = 0;
    for (unsigned int i = 0; i < sizeof(m_order); i++) {
        hash = (hash << 8) + name[m_order[i]];
    }
    CopyString(m_name, (const char*) name);

    return (short) (parity * sum) + hash;
}

// FUNCTION: RCRACERS 0x0043b310
TBVolume* __fastcall FindVolume(const char* p_name, TBVolume* p_volume, unsigned char p_skip)
{
    TBVolume* volume;
    if (p_volume) {
        volume = p_skip ? p_volume->m_next : p_volume;
    }
    else {
        volume = g_volumes;
    }

    for (; volume; volume = volume->m_next) {
        if (!volume->m_entries) {
            if (FileExists(volume->GetPath(p_name), 1)) {
                return volume;
            }
        }
        else {
            int hash = volume->Hash(p_name);
            for (int i = 0; i < volume->m_count; i++) {
                if (volume->m_entries[i].m_hash == hash) {
                    volume->m_offset = volume->m_entries[i].m_offset;
                    volume->m_hash = hash;
                    return volume;
                }
            }
        }
    }

    return volume;
}

// FUNCTION: RCRACERS 0x0043b3b0
const char* TBVolume::GetPath(const char* p_name)
{
    if (!m_entries && p_name) {
        wsprintfA(g_volumePath, "%s\\%s", m_path, GetFileName(p_name));
        return g_volumePath;
    }

    return m_path;
}

// FUNCTION: RCRACERS 0x0043b400
TBFile::TBFile()
{
    memset(&m_start, 0, sizeof(TBFile) - sizeof(void*));
}

// FUNCTION: RCRACERS 0x0043b420
bool TBFile::FindChunk(const char* p_tag, int p_index)
{
    return 0;
}

// FUNCTION: RCRACERS 0x0043b430
bool TBFile::BeginChunk(const char* p_tag)
{
    return 0;
}

// FUNCTION: RCRACERS 0x0043b440
bool TBFile::EndChunk()
{
    return 0;
}

// FUNCTION: RCRACERS 0x0043b450
TBFile::~TBFile()
{
    Close();
}

// FUNCTION: RCRACERS 0x0043b460
int __fastcall LoadVersion(const char* p_path, int p_priority)
{    return !AddVolume(FindVolumeFile(p_path), p_priority);
}

// FUNCTION: RCRACERS 0x0043b480
bool FindFile(const char* p_name, char* p_path, int* p_offset, int* p_size)
{
    FILE* file = fopen(p_name, "rb");
    if (file) {
        CopyString(p_path, p_name);
        if (p_offset) {
            *p_offset = 0;
        }
        if (p_size) {
            fseek(file, 0, SEEK_END);
            *p_size = ftell(file);
        }
        fclose(file);
        return 1;
    }

    int size;

    EnterCriticalSection(&g_volumeLock);
    TBVolume* volume = FindVolume(p_name, 0, 1);
    while (volume) {
        file = fopen(volume->GetPath(p_name), "rb");
        if (file) {
            if (!volume->m_entries) {
                CopyString(p_path, volume->GetPath(p_name));
                if (p_offset) {
                    *p_offset = 0;
                }
                if (p_size) {
                    fseek(file, 0, SEEK_END);
                    *p_size = ftell(file);
                }
                fclose(file);
                LeaveCriticalSection(&g_volumeLock);
                return 1;
            }

            fseek(file, volume->m_offset, SEEK_SET);
            char header[0x18];
            fread(header, volume->m_version < 2000 ? 13 : 0x18, 1, file);
            fread(&size, 4, 1, file);
            fclose(file);

            if (!CompareNoCase(header, volume->m_name)) {
                break;
            }
        }
        volume = FindVolume(p_name, volume, 1);
    }

    if (volume) {
        CopyString(p_path, volume->m_path);
        if (p_offset) {
            *p_offset = volume->m_offset + 0x1c;
        }
        if (p_size) {
            *p_size = size;
        }
    }
    LeaveCriticalSection(&g_volumeLock);

    return volume != 0;
}

// FUNCTION: RCRACERS 0x0043b650
bool TBFile::Open(const char* p_path, const char* p_mode)
{
    if (!m_file && p_path) {
        if (FindChar(p_path, '|')) {
            return OpenVolumeFile(p_path, p_mode);
        }

        m_file = fopen(p_path, p_mode);
        if (m_file) {
            return 1;
        }

        if (!FindCharNoCase(p_mode, 'w') && !FindCharNoCase(p_mode, 'a')) {
            EnterCriticalSection(&g_volumeLock);
            TBVolume* volume = FindVolume(p_path, 0, 1);
            while (volume) {
                m_file = fopen(volume->GetPath(p_path), p_mode);
                if (m_file) {
                    if (!volume->m_entries) {
                        LeaveCriticalSection(&g_volumeLock);
                        return 1;
                    }

                    fseek(m_file, volume->m_offset, SEEK_SET);
                    char header[0x18];
                    fread(header, volume->m_version < 2000 ? 13 : 0x18, 1, m_file);
                    if (!CompareNoCase(header, volume->m_name)) {
                        break;
                    }
                    fclose(m_file);
                    m_file = 0;
                }
                volume = FindVolume(p_path, volume, 1);
            }

            if (!volume) {
                LeaveCriticalSection(&g_volumeLock);
            }
            else {
                fread(&m_size, 4, 1, m_file);
                m_start = ftell(m_file);
                m_position = 0;
                LeaveCriticalSection(&g_volumeLock);
                return 1;
            }
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043b7f0
bool TBFile::OpenVolumeFile(const char* p_path, const char* p_mode)
{
    if (!m_file && p_path && FindChar(p_path, '|') && !FindCharNoCase(p_mode, 'w') && !FindCharNoCase(p_mode, 'a')) {
        char volumePath[300];
        CopyString(volumePath, p_path);
        CopyString(FindChar(volumePath, '|'), 0);
        CopyString(volumePath, GetFullPath(0, volumePath));
        const char* name = FindChar(p_path, '|') + 1;

        EnterCriticalSection(&g_volumeLock);
        TBVolume* volume = g_volumes;
        while (volume && CompareNoCase(volumePath, volume->m_path)) {
            volume = volume->m_next;
        }

        bool added = 0;
        if (!volume) {
            if (!AddVolume(volumePath, -1)) {
                LeaveCriticalSection(&g_volumeLock);
                return 0;
            }
            volume = g_volumes;
            added = 1;
        }

        if (FindVolume(name, volume, 0) != volume) {
            if (added) {
                delete volume;
            }
            LeaveCriticalSection(&g_volumeLock);
            return 0;
        }

        m_file = fopen(volume->GetPath(name), p_mode);
        if (m_file && volume->m_entries) {
            fseek(m_file, volume->m_offset, SEEK_SET);
            char header[0x18];
            fread(header, volume->m_version < 2000 ? 13 : 0x18, 1, m_file);
            if (CompareNoCase(header, volume->m_name)) {
                fclose(m_file);
                m_file = 0;
            }
            else {
                fread(&m_size, 4, 1, m_file);
                m_start = ftell(m_file);
                m_position = 0;
            }
        }
        if (added) {
            delete volume;
        }
        LeaveCriticalSection(&g_volumeLock);
        return m_file != 0;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043ba00
int TBFile::Close()
{
    int result = -1;

    while (EndChunk()) {
    }
    if (m_file) {
        result = fclose(m_file);
    }
    memset(&m_start, 0, sizeof(TBFile) - sizeof(void*));

    return result;
}

// FUNCTION: RCRACERS 0x0043ba40
unsigned int TBFile::Read(void* p_buffer, unsigned int p_length)
{
    unsigned int result = 0;

    if (m_file && p_buffer && p_length) {
        if (m_size) {
            unsigned int rest = m_size - m_position;
            if (p_length > rest) {
                p_length = rest;
            }
        }
        result = fread(p_buffer, 1, p_length, m_file);
        m_position += p_length;
    }

    return result;
}

// FUNCTION: RCRACERS 0x0043ba90
unsigned int TBFile::Write(const void* p_buffer, unsigned int p_length)
{
    unsigned int result = 0;

    if (m_file && p_buffer && p_length) {
        result = fwrite(p_buffer, 1, p_length, m_file);
    }

    return result;
}

// FUNCTION: RCRACERS 0x0043bac0
int TBFile::Tell()
{
    if (!m_file) {
        return -1;
    }
    if (m_size) {
        return m_position;
    }

    return ftell(m_file);
}

// FUNCTION: RCRACERS 0x0043bae0
int TBFile::Seek(int p_offset, int p_origin)
{
    if (!m_file) {
        return -1;
    }

    int result;
    if (m_size) {
        int position = p_offset;
        if (p_origin == SEEK_CUR) {
            position = m_position + p_offset;
        }
        else if (p_origin == SEEK_END) {
            position = m_size - p_offset;
        }

        if (position < 0) {
            position = 0;
        }
        if ((unsigned int) position > m_size) {
            position = m_size;
        }

        m_position = position;
        result = position;
        fseek(m_file, m_start + position, SEEK_SET);
    }
    else {
        fseek(m_file, p_offset, p_origin);
        result = ftell(m_file);
    }
    return result;
}

// FUNCTION: RCRACERS 0x0043bb70
int TBFile::ReadString(char* p_buffer, int p_size)
{
    int count = 0;

    if (p_buffer) {
        if (!p_size) {
            p_size = -1;
        }
        while (p_size--) {
            count++;
            Read(p_buffer, 1);
            if (!*p_buffer++) {
                break;
            }
        }
    }

    return count;
}

// FUNCTION: RCRACERS 0x0043bbc0
unsigned int TBFile::WriteString(const char* p_text, unsigned int p_size)
{
    unsigned int result = 0;

    if (p_text) {
        unsigned int length = StringLength(p_text) + 1;
        if (p_size && length > p_size) {
            length = p_size;
        }
        result = Write(p_text, length);
    }

    return result;
}

// FUNCTION: RCRACERS 0x0043bc00
bool __fastcall FileExists(const char* p_path, unsigned char p_diskOnly)
{
    if (!p_diskOnly) {
        TBVolume* volume = FindVolume(p_path, 0, 1);
        while (volume) {
            FILE* file = fopen(volume->GetPath(p_path), "rb");
            if (file) {
                if (!volume->m_entries) {
                    fclose(file);
                    return 1;
                }

                fseek(file, volume->m_offset, SEEK_SET);
                char header[0x18];
                fread(header, volume->m_version < 2000 ? 13 : 0x18, 1, file);
                fclose(file);
                if (!CompareNoCase(header, volume->m_name)) {
                    return 1;
                }
            }
            volume = FindVolume(p_path, volume, 1);
        }
    }

    WIN32_FIND_DATAA data;
    HANDLE find = FindFirstFileA(p_path, &data);
    if (find != INVALID_HANDLE_VALUE) {
        FindClose(find);
    }

    return find != INVALID_HANDLE_VALUE;
}

// the current directory, the directories among the volumes, then the directory of the program
// FUNCTION: RCRACERS 0x0043bcf0
const char* __fastcall FindVolumeFile(const char* p_name)
{
    TBVolume* volume = g_volumes;
    const char* directory;
    const char* path;

    for (int i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            directory = ".";
            break;
        case 1:
            while (volume && volume->m_entries) {
                volume = volume->m_next;
            }
            if (volume) {
                directory = volume->m_path;
                volume = volume->m_next;
                i = 0;
            }
            break;
        case 2:
            GetModuleFileNameA(g_instance, g_programDirectory, 300);
            CopyString((char*) GetFileName(g_programDirectory), 0);
            directory = g_programDirectory;
            break;
        }

        path = GetFullPath(directory, p_name);
        if (FileExists(path, 1)) {
            return path;
        }
    }

    return 0;
}
