// Registry of names with numeric ids, one sorted list per table
#include "chaos/io/bfile.h"
#include "chaos/misc/error.h"
#include "chaos/misc/memory.h"
#include "chaos/misc/names.h"
#include "util/string.h"

#include <stddef.h>

// GLOBAL: RCRACERS 0x010dfa30
int g_mediumNames;

// GLOBAL: RCRACERS 0x010dfa34
NameEntry* g_freeSmallNames;

// GLOBAL: RCRACERS 0x010dfa38
NameEntry* g_freeMediumNames;

// GLOBAL: RCRACERS 0x010dfa3c
int g_smallNames;

// GLOBAL: RCRACERS 0x010dfa40
NameEntry* g_nameTables;

// GLOBAL: RCRACERS 0x010dfa44
int g_nameTableCount;

#define SMALL_NAME 0x19
#define MEDIUM_NAME 0x21

// the entry of the list that matches, p_previous ends up in front of it
inline NameEntry* FindEntry(NameEntry*& p_previous, unsigned int p_id, const char* p_name)
{
    NameEntry* previous = p_previous;
    NameEntry* entry = previous->m_next;

    for (; entry; previous = entry, entry = entry->m_next) {
        if ((p_id == entry->m_id && !p_name) || (!CompareNoCase(entry->m_name, p_name) && !p_id) ||
            (p_id == entry->m_id && !CompareNoCase(entry->m_name, p_name))) {
            break;
        }
    }

    p_previous = previous;
    return entry;
}

// FUNCTION: RCRACERS 0x00449f40
int AddNameBlock(int p_tables, int p_small, int p_medium)
{
    if (g_nameTables) {
        p_tables = 0;
    }
    else if (!p_tables) {
        p_tables = 1;
    }

    NameEntry* entry = (NameEntry*) AllocMemory(
        p_tables * sizeof(NameEntry) + p_small * SMALL_NAME + p_medium * MEDIUM_NAME, 3);

    if (!entry) {
        return 0;
    }

    entry->m_flags |= 1;

    if (p_tables) {
        g_nameTableCount = p_tables;
        g_nameTables = entry;

        while (p_tables--) {
            entry->m_flags |= 0x10;
            entry++;
        }
    }

    g_smallNames += p_small;

    while (p_small--) {
        entry->m_flags |= 2;
        entry->m_next = g_freeSmallNames;
        g_freeSmallNames = entry;
        entry = (NameEntry*) ((char*) entry + SMALL_NAME);
    }

    g_mediumNames += p_medium;

    while (p_medium--) {
        entry->m_flags |= 4;
        entry->m_next = g_freeMediumNames;
        g_freeMediumNames = entry;
        entry = (NameEntry*) ((char*) entry + MEDIUM_NAME);
    }

    return 1;
}

// FUNCTION: RCRACERS 0x0044a030
unsigned int AddName(unsigned int p_table, unsigned int p_id, const char* p_name)
{
    if (!p_table || !p_name) {
        return 0;
    }

    if (!g_nameTables && !AddNameBlock(0x10, 0x100, 0)) {
        return 0;
    }

    NameEntry* entry = FindName(p_table, p_id, p_name);

    if (entry) {
        return entry->m_id;
    }

    NameEntry* table = FindNameTable(p_table);

    if (!table) {
        // the first free table
        int count = g_nameTableCount;
        NameEntry* other = g_nameTables;

        while (count && !table) {
            if (!other->m_id) {
                table = other;
            }

            other++;
            count--;
        }

        if (!table) {
            g_lastError = 5;
            return 0;
        }
    }

    table->m_id = p_table;

    if (p_id) {
        entry = FindName(p_table, p_id, 0);

        if (entry) {
            if (CompareNoCase(entry->m_name, p_name)) {
                g_lastError = 6;
                return 0;
            }

            return p_id;
        }
    }

    int length = StringLength(p_name);

    entry = 0;

    if ((unsigned int) length <= 12 && (g_freeSmallNames || AddNameBlock(0, 0x40, 0))) {
        entry = g_freeSmallNames;
        g_freeSmallNames = entry->m_next;
    }
    else if ((unsigned int) length <= 20 && (g_freeMediumNames || AddNameBlock(0, 0, 0x40))) {
        entry = g_freeMediumNames;
        g_freeMediumNames = entry->m_next;
    }

    if (!entry) {
        entry = (NameEntry*) AllocMemory(length + sizeof(NameEntry), 3);

        if (!entry) {
            return 0;
        }

        entry->m_flags = 9;
    }

    CopyString(entry->m_name, p_name);

    if (!p_id) {
        p_id = 1;

        for (NameEntry* later = table->m_next; later; later = later->m_next) {
            if (later->m_id == p_id) {
                p_id = later->m_id + 1;
            }
        }
    }

    entry->m_id = p_id;

    NameEntry* previous = 0;
    NameEntry* next = table->m_next;

    while (next && next->m_id < p_id) {
        previous = next;
        next = next->m_next;
    }

    entry->m_next = next;

    if (previous) {
        previous->m_next = entry;
    }
    else {
        table->m_next = entry;
    }

    return p_id;
}

// FUNCTION: RCRACERS 0x0044a1e0
int RemoveName(unsigned int p_table, unsigned int p_id, const char* p_name)
{
    NameEntry* previous = FindNameTable(p_table);

    if (!previous) {
        return 0;
    }

    NameEntry* entry = FindEntry(previous, p_id, p_name);

    if (!entry) {
        return 0;
    }

    previous->m_next = entry->m_next;
    unsigned char flags = entry->m_flags;

    if ((flags & 8) && (flags & 1)) {
        FreeMemory(entry);
        return 1;
    }

    if (flags & 2) {
        entry->m_next = g_freeSmallNames;
        g_freeSmallNames = entry;
        return 1;
    }

    if (flags & 4) {
        entry->m_next = g_freeMediumNames;
        g_freeMediumNames = entry;
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044a2b0
char* GetName(unsigned int p_table, unsigned int p_id)
{
    NameEntry* entry = FindName(p_table, p_id, 0);

    if (!entry) {
        return 0;
    }

    return entry->m_name;
}

// FUNCTION: RCRACERS 0x0044a2c0
unsigned int FindNameId(unsigned int p_table, const char* p_name)
{
    NameEntry* entry = FindName(p_table, 0, p_name);

    if (!entry) {
        return 0;
    }

    return entry->m_id;
}

// FUNCTION: RCRACERS 0x0044a2e0
int RemoveNames(unsigned int p_table)
{
    NameEntry* table = FindNameTable(p_table);

    if (!table) {
        return 0;
    }

    int count = 0;
    NameEntry* entry = table->m_next;

    while (entry) {
        NameEntry* next = entry->m_next;
        RemoveName(p_table, entry->m_id, 0);
        entry = next;
        count++;
    }

    table->m_id = 0;
    return count;
}

// FUNCTION: RCRACERS 0x0044a320
int LoadNames(unsigned int p_table, TBBFile* p_file, const char* p_tag)
{
    if (p_table && p_file && (!p_tag || p_file->FindChunk(p_tag, 0))) {
        unsigned short value;
        char name[0x200];
        p_file->Read(&value, 2);
        int added = 0;
        unsigned int count = (unsigned short) value;

        while (count--) {
            p_file->Read(&value, 2);

            if (p_file->ReadString(name, sizeof(name)) == sizeof(name)) {
                return added;
            }

            if (!AddName(p_table, (unsigned short) value, name)) {
                if (g_lastError != 6) {
                    break;
                }
            }
            else {
                added++;
            }
        }

        return added;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0044a3f0
NameEntry* FindNameTable(unsigned int p_table)
{
    NameEntry* table = g_nameTables;
    int count = g_nameTableCount;
    NameEntry* result = 0;

    while (count && !result) {
        if (table->m_id == p_table) {
            result = table;
        }

        table++;
        count--;
    }

    return result;
}

// FUNCTION: RCRACERS 0x0044a420
NameEntry* FindName(unsigned int p_table, unsigned int p_id, const char* p_name)
{
    NameEntry* entry = FindNameTable(p_table);

    if (!entry) {
        return 0;
    }

    for (entry = entry->m_next; entry; entry = entry->m_next) {
        if ((p_id == entry->m_id && !p_name) || (!CompareNoCase(entry->m_name, p_name) && !p_id) ||
            (p_id == entry->m_id && !CompareNoCase(entry->m_name, p_name))) {
            break;
        }
    }

    return entry;
}
