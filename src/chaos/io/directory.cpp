#include "chaos/io/directory.h"
#include "util/string.h"

#include <direct.h>

// FUNCTION: RCRACERS 0x0044ae60
int __fastcall RemoveDirectoryPath(const char* p_path)
{
    char path[260];

    if (!p_path) {
        return 0;
    }

    CopyString(path, p_path);
    return _rmdir(path) == 0;
}
