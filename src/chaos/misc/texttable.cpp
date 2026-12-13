// loading, looking up and releasing the string tables
// NO-EH (the original has no unwind tables here)
#include "chaos/io/bfile.h"
#include "chaos/misc/memory.h"
#include "chaos/misc/stringtable.h"
#include "shell/controls.h"
#include "util/string.h"

#include <string.h>
#include <windows.h>

char* __fastcall FindLast(const char* p_text, char p_char); // 0x43c800
int __fastcall ReleaseStringTable(int p_id);                // 0x43cc30

extern TBStringTable* g_stringTables; // chaos/misc/stringtable.cpp

// GLOBAL: RCRACERS 0x010dcc9c
char g_textBuffer[0x400];

// FUNCTION: RCRACERS 0x0043c920
TBStringTable::~TBStringTable()
{
    if (g_stringTables == this) {
        g_stringTables = m_nextTable;
        return;
    }

    TBStringTable* text = g_stringTables;
    while (text && text->m_nextTable != this) {
        text = text->m_nextTable;
    }
    if (text) {
        text->m_nextTable = m_nextTable;
    }
}

// FUNCTION: RCRACERS 0x0043c970
TBStringTable* __fastcall LoadStringTable(int p_id, const char* p_path, int p_flags)
{
    TBBFile file;
    HMODULE module = 0;
    TBStringTable* text = dynamic_cast<TBStringTable*>(FindTBResource(p_path));
    if (text) {
        text->AddRef(1);
    }
    else {
        const char* extension = FindLast(p_path, '.');
        if (!CompareNoCase(extension, ".dll") || !CompareNoCase(extension, ".exe")) {
            module = LoadLibraryA(p_path);
        }
        if (!module && !file.Open(p_path, "rb")) {
            return 0;
        }

        text = new TBStringTable;
        if (!text) {
            if (module) {
                FreeLibrary(module);
            }
            return 0;
        }

        text->Register(p_path);
        text->m_firstId = p_id;
        text->m_flags = p_flags;

        if (module) {
            text->m_module = module;
        }
        else {
            file.Seek(0, 2);
            int size = file.Tell();
            if ((text->m_buffer = (char*) AllocMemory(size, 0)) == 0) {
                text->Release();
                return 0;
            }
            file.Seek(0, 0);
            file.Read(text->m_buffer, size);
            file.Close();

            // the lines in place: backslash escapes are resolved, line ends become 0
            char* source = text->m_buffer;
            char* dest = source;
            while (source < text->m_buffer + size) {
                int c = *source++;
                if (c == '\\') {
                    if (!(p_flags & 1)) {
                        c = *source++;
                        if (c == '\r') {
                            continue;
                        }
                        if (c == 'r' || c == 'n') {
                            c = '\n';
                        }
                    }
                    *dest++ = c;
                }
                else if (c == '\r') {
                    *dest++ = 0;
                }
                else if (c != '\n') {
                    *dest++ = c;
                }
            }

            if (dest < source) {
                int rest = source - dest;
                memset(dest, 0, rest);
                size -= rest;
            }

            char* at = text->m_buffer;
            text->m_count = 0;
            while (at < text->m_buffer + size) {
                text->m_count += *at++ == 0;
            }

            if ((text->m_strings = (char**) AllocMemory(text->m_count * 4 + 4, 1)) == 0) {
                text->Release();
                return 0;
            }

            char** entry = text->m_strings;
            at = text->m_buffer;
            *entry++ = at;
            while (at < text->m_buffer + size) {
                if (!*at++) {
                    *entry++ = at;
                }
            }
        }
    }

    return text;
}

// FUNCTION: RCRACERS 0x0043cbe0
bool TBStringTable::Release()
{
    if (!TBResource::Release()) {
        return false;
    }

    FreeMemory(m_buffer);
    FreeMemory(m_strings);
    if (m_module) {
        FreeLibrary((HMODULE) m_module);
    }
    delete this;
    return true;
}

// FUNCTION: RCRACERS 0x0043cc30
int __fastcall ReleaseStringTable(int p_id)
{
    TBStringTable* text = FindStringTable(p_id);
    if (text && text->Release()) {
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043cc50
TBStringTable* __fastcall FindStringTable(int p_id)
{
    TBStringTable* text;
    for (text = g_stringTables; text; text = text->m_nextTable) {
        unsigned int first = text->m_firstId;
        if ((unsigned int) p_id >= first) {
            if ((unsigned int) p_id < first + text->m_count) {
                break;
            }
            // a module has the ids of the next 10000
            if (text->m_module && (unsigned int) p_id < first + 10000) {
                break;
            }
        }
    }

    return text;
}

// FUNCTION: RCRACERS 0x0043cc90
const char* __fastcall GetTableString(int p_id)
{
    TBStringTable* text = FindStringTable(p_id);
    if (!text) {
        return 0;
    }

    if (text->m_module) {
        char buffer[0x400];
        if (!LoadStringA((HMODULE) text->m_module, p_id, buffer, sizeof(buffer))) {
            return 0;
        }

        char* out = g_textBuffer;
        const char* in = buffer;
        while (*in) {
            if (*in == '\\') {
                in++;
                if (*in == 'r' || *in == 'n') {
                    *out = '\n';
                }
                else {
                    *out = *in;
                }
            }
            else {
                *out = *in;
            }
            out++;
            in++;
        }
        *out = 0;
        return g_textBuffer;
    }

    return text->m_strings[p_id - text->m_firstId];
}
