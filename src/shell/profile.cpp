// the settings in the .ini file next to the program
#include <windows.h>
#include <string.h>

#include "chaos/gui/editbutton.h"
#include "chaos/io/inifile.h"
#include "chaos/misc/memory.h"
#include "util/string.h"

char* __fastcall FindLast(const char* p_text, char p_char);       // 0x43c800
bool __fastcall FileExists(const char* p_path, unsigned char p_unk);  // 0x43bc00
char* __fastcall GetFullPath(const char* p_directory, const char* p_path); // 0x4408c0

void InitProfilePaths(); // 0x409f80
// 0x40a090
char* LoadProfileString(const char* p_section, const char* p_key, const char* p_default, const char* p_path);

// GLOBAL: RCRACERS 0x00470788
char g_iniPath[300];

// GLOBAL: RCRACERS 0x004708b4
char g_iniValue[0x1000];

// GLOBAL: RCRACERS 0x004718b4
char g_iniSection[300];

// the file has the name of the program, a file of the same name in the current directory wins
// FUNCTION: RCRACERS 0x00409f80
void InitProfilePaths()
{
    char path[300];

    if (!g_iniPath[0]) {
        GetModuleFileNameA(g_instance, path, 300);
        CopyString(g_iniPath, path);
        CopyString(FindLast(g_iniPath, '.'), ".INI");

        char* name = FindLast(g_iniPath, '\\');

        if (name) {
            CopyString(g_iniSection, name + 1);

            if (FileExists(g_iniSection, 0)) {
                CopyString(g_iniPath, GetFullPath(0, g_iniSection));
            }

            CopyString(FindLast(g_iniSection, '.'), 0);
        }
    }
}

// FUNCTION: RCRACERS 0x0040a040
int LoadProfileInt(const char* p_section, const char* p_key, int p_default, const char* p_path)
{
    char text[40];
    wsprintfA(text, "%d", p_default);
    return StringToInt(LoadProfileString(p_section, p_key, text, p_path));
}

// without a key the list of the keys, in memory of the caller
// FUNCTION: RCRACERS 0x0040a090
char* __fastcall LoadProfileString(const char* p_section, const char* p_key, const char* p_default,
                                   const char* p_path)
{
    if (!p_section || !p_path) {
        if (!g_iniPath[0]) {
            InitProfilePaths();
        }

        if (!p_section) {
            p_section = g_iniSection;
        }

        if (!p_path) {
            p_path = g_iniPath;
        }
    }

    if (p_path && p_section) {
        GetPrivateProfileStringA(p_section, p_key, "tirsnf", g_iniValue, sizeof(g_iniValue), p_path);
    }

    if (!p_path || !p_section || !CompareNoCase(g_iniValue, "tirsnf")) {
        CopyString(g_iniValue, p_default);
    }

    if (!p_key) {
        const char* entry = g_iniValue;
        int size = 1;

        while (*entry) {
            int length = StringLength(entry) + 1;
            entry += length;
            size += length;
        }

        char* list = (char*) AllocMemory(size, 0);

        if (list) {
            memmove(list, g_iniValue, size);
        }

        return list;
    }

    return g_iniValue;
}

// FUNCTION: RCRACERS 0x0040a170
bool SaveProfileInt(const char* p_section, const char* p_key, int p_value, const char* p_path)
{
    char text[40];
    wsprintfA(text, "%d", p_value);
    return SaveProfileString(p_section, p_key, text, p_path);
}

// FUNCTION: RCRACERS 0x0040a1b0
bool SaveProfileString(const char* p_section, const char* p_key, const char* p_value, const char* p_path)
{
    if (!p_section || !p_path) {
        if (!g_iniPath[0]) {
            InitProfilePaths();
        }

        if (!p_section) {
            p_section = g_iniSection;
        }

        if (!p_path) {
            p_path = g_iniPath;
        }
    }

    if (p_path && p_section) {
        return WritePrivateProfileStringA(p_section, p_key, p_value, p_path) != 0;
    }

    return false;
}
