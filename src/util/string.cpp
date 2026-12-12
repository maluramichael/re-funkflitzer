#include <stddef.h>

// Copy with null checks, returns the terminating null like stpcpy.
// FUNCTION: RCRACERS 0x0043c600
char* CopyString(char* p_dest, const char* p_source)
{
    if (p_source) {
        if (p_dest) {
            while ((*p_dest++ = *p_source++) != '\0') {
            }
            p_dest--;
        }
    }
    else if (p_dest) {
        *p_dest = '\0';
    }

    return p_dest;
}
