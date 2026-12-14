// names of files and directories
// NO-EH (the original has no unwind tables here)
#include "chaos/io/path.h"
#include "util/string.h"

#include <ctype.h>
#include <direct.h>
#include <windows.h>

char* __fastcall AppendString(char* p_dest, const char* p_source); // 0x43c670
char* __fastcall FindChar(const char* p_text, char p_char);        // 0x43c770, 0 = not in it
char* __fastcall FindLast(const char* p_text, char p_char);        // 0x43c800, 0 = not in it
const char* __fastcall GetFileName(const char* p_path);            // 0x43c880

// GLOBAL: RCRACERS 0x010dd0b8
char g_relativePath[300];

// GLOBAL: RCRACERS 0x010dd320
char g_directoryOfPath[256];

// GLOBAL: RCRACERS 0x010dd420
char g_fullPath[256];

// FUNCTION: RCRACERS 0x0043fe20
const char* __fastcall MakeRelativePath(const char* p_base, const char* p_path)
{
    char* from;
    if (!p_path) {
        return 0;
    }
    char* to;

    if (!p_base) {
        p_base = ".";
    }

    char base[300];
    GetFullPathNameA(p_base, sizeof(base), base, 0);
    char path[300];
    char* slash;
    GetFullPathNameA(p_path, sizeof(path), path, 0);
    to = path;
    slash = FindLast(base, '\\');

    if (FindLast(base, '.') > slash) {
        CopyString(FindLast(base, '\\'), 0);
    }
    from = base;
    to = path;

    if (base[StringLength(base) - 1] != '\\') {
        AppendString(base, "\\");
    }
    {
        while (*from && *to && toupper(*from) == toupper(*to)) {
            from++;
            to++;
        }
        if (*to == '.' && to > path) {
            if (to[-1] != '\\') {
                --from;
                --to;
            }
        }

        while (from > base) {
            if (*from == '\\' || *from == ':') {
                break;
            }

            from--;
            to--;
        }
        if (*from != '\\') {
            CopyString(g_relativePath, path);
        } else {
            if (from > base && from[-1] == '\\') {
                --from;
                to--;
            }

            if (*from == '\\' && from != base) {
                g_relativePath[0] = 0;
                from++;

                do {
                    if (*from == '\\') {
                        AppendString(g_relativePath, "..\\");
                    }
                } while (*from++);

                AppendString(g_relativePath, to + 1);
            } else {
                CopyString(g_relativePath, path);
            }
        }
    }

    return g_relativePath;
}

// FUNCTION: RCRACERS 0x004407b0
int __fastcall ChangeDirectory(const char* p_path)
{
    int changed = SetCurrentDirectoryA(p_path);

    if (!changed) {
        if (FindLast(p_path, '.') > FindLast(p_path, '\\')) {
            char directory[260];
            CopyString(directory, p_path);
            AppendString(directory, "\\..");
            return SetCurrentDirectoryA(directory);
        }
    }

    return changed;
}

// FUNCTION: RCRACERS 0x00440820
const char* __fastcall GetDirectoryOfPath(const char* p_path)
{
    CopyString(g_directoryOfPath, p_path);
    CopyString((char*) GetFileName(g_directoryOfPath), 0);
    return g_directoryOfPath;
}

// FUNCTION: RCRACERS 0x00440850
int __fastcall GetDirectory(int p_drive, char* p_path)
{
    char directory[260];

    if (!p_path) {
        return 0;
    }

    if (p_drive >= 'A' && p_drive <= 'Z') {
        p_drive -= 'A' - 1;
    }

    if (p_drive >= 'a' && p_drive <= 'z') {
        p_drive -= 'a' - 1;
    }

    if (!_getdcwd(p_drive, directory, sizeof(directory))) {
        return 0;
    }

    CopyString(p_path, directory);
    return 1;
}

// FUNCTION: RCRACERS 0x004408c0
char* __fastcall GetFullPath(const char* p_directory, const char* p_name)
{
    char* filePart = 0;

    if (p_directory && !*p_directory) {
        p_directory = 0;
    }

    if (p_name && !*p_name) {
        p_name = 0;
    }

    if (!p_directory) {
        p_directory = ".";
    }

    char path[300];
    GetFullPathNameA(p_directory, sizeof(path), path, &filePart);

    if (FindChar(filePart, '.')) {
        *filePart = 0;
    }

    if (p_name && (p_name[1] == ':' || p_name[0] == '\\')) {
        GetFullPathNameA(p_name, sizeof(path), path, &filePart);
    }
    else {
        if (path[StringLength(path) - 1] != '\\') {
            AppendString(path, "\\");
        }

        AppendString(path, p_name);
    }

    GetFullPathNameA(path, sizeof(g_fullPath), g_fullPath, 0);
    return g_fullPath;
}
