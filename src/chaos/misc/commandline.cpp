// the command line split into the arguments of the program
#include "chaos/misc/memory.h"
#include "util/string.h"

extern char** g_arguments;

// returns the number of arguments, quotes keep spaces together and are removed
// FUNCTION: RCRACERS 0x0043ad20
int __fastcall SplitCommandLine(char* p_commandLine)
{
    if (g_arguments) {
        FreeMemory(g_arguments);
        g_arguments = 0;
    }

    int count = 0;
    char* text = p_commandLine;

    while (text) {
        if (!*text) {
            break;
        }
        while (*text && *text == ' ') {
            text++;
        }
        if (*text) {
            count++;
            while (*text && *text != ' ') {
                if (*text == '"') {
                    do {
                        text++;
                    } while (*text && *text != '"');
                    if (*text) {
                        text++;
                    }
                }
                else {
                    text++;
                }
            }
        }
    }

    if (!count) {
        return 0;
    }

    // the pointers, then the arguments
    char* block = (char*) AllocMemory(StringLength(p_commandLine) + count * sizeof(char*) + 5, 1);
    if (!block) {
        return 0;
    }
    g_arguments = (char**) block;

    char* out = block + count * sizeof(char*) + 4;
    char* in = p_commandLine;

    for (int i = 0; i < count; i++) {
        g_arguments[i] = out;
        while (*in && *in == ' ') {
            in++;
        }
        while (*in && *in != ' ') {
            if (*in == '"') {
                in++;
                while (*in && *in != '"') {
                    *out++ = *in++;
                }
                if (*in) {
                    in++;
                }
            }
            else {
                *out++ = *in++;
            }
        }
        *out++ = '\0';
    }

    return count;
}
