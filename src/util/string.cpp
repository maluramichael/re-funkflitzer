#include <ctype.h>
#include <stddef.h>

// FUNCTION: RCRACERS 0x0043c5e0
int StringLength(const char* p_text)
{
    int length = 0;

    if (p_text) {
        while (*p_text++) {
            length++;
        }
    }

    return length;
}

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

// at most p_size bytes, without the terminating null if there is no room
// FUNCTION: RCRACERS 0x0043c630
char* CopyStringN(char* p_dest, const char* p_source, int p_size)
{
    if (p_source && p_dest) {
        while (*p_source) {
            if (!p_size--) {
                return p_dest;
            }
            *p_dest++ = *p_source++;
        }
        if (p_size) {
            *p_dest = '\0';
        }
    }

    return p_dest;
}

// returns the new terminating null; without p_dest the length of nothing, as in the original
// FUNCTION: RCRACERS 0x0043c670
char* AppendString(char* p_dest, const char* p_source)
{
    if (!p_source) {
        return 0;
    }
    if (!p_dest) {
        return (char*) StringLength(p_dest);
    }

    while (*p_dest) {
        p_dest++;
    }

    return CopyString(p_dest, p_source);
}

// like stricmp with null checks
// FUNCTION: RCRACERS 0x0043c6a0
int CompareNoCase(const char* p_a, const char* p_b)
{
    if (!p_a) {
        return p_b ? -1 : 0;
    }
    if (!p_b) {
        return 1;
    }

    int a;
    int b;
    do {
        a = tolower((unsigned char) *p_a++);
        b = tolower((unsigned char) *p_b++);
    } while (a && a == b);

    return a - b;
}

// like strncmp with null checks
// FUNCTION: RCRACERS 0x0043c6f0
int CompareStringN(const char* p_a, const char* p_b, int p_count)
{
    unsigned int a = 0;
    unsigned int b = 0;

    if (!p_a) {
        return p_b ? -1 : 0;
    }
    if (!p_b) {
        return 1;
    }

    if (p_count) {
        do {
            a = (unsigned char) *p_a++;
            b = (unsigned char) *p_b++;
        } while (--p_count && a && a == b);
    }

    return a - b;
}

// like strcmp with null checks
// FUNCTION: RCRACERS 0x0043c740
int CompareText(const char* p_a, const char* p_b)
{
    if (!p_a) {
        return p_b ? -1 : 0;
    }
    if (!p_b) {
        return 1;
    }

    unsigned int a;
    unsigned int b;
    do {
        a = (unsigned char) *p_a++;
        b = (unsigned char) *p_b++;
    } while (a && a == b);

    return a - b;
}

// FUNCTION: RCRACERS 0x0043c770
char* FindChar(const char* p_text, char p_char)
{
    if (p_text) {
        for (; *p_text; p_text++) {
            if (*p_text == (unsigned char) p_char) {
                break;
            }
        }
        if (*p_text) {
            return (char*) p_text;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043c7a0
char* FindCharNoCase(const char* p_text, char p_char)
{
    if (p_text) {
        p_char = tolower((unsigned char) p_char);
        for (; *p_text; p_text++) {
            if (tolower((unsigned char) *p_text) == (unsigned char) p_char) {
                break;
            }
        }
        if (*p_text) {
            return (char*) p_text;
        }
    }

    return 0;
}

// the last one, 0 = not in it
// FUNCTION: RCRACERS 0x0043c800
char* FindLast(const char* p_text, char p_char)
{
    const char* last = p_text + StringLength(p_text);

    if (last) {
        while (last > p_text && *last != p_char) {
            last--;
        }
        if (*last == (unsigned char) p_char) {
            return (char*) last;
        }
    }

    return 0;
}

// spaces and control characters first, then a sign and digits
// FUNCTION: RCRACERS 0x0043c830
int StringToInt(const char* p_text)
{
    int value = 0;
    int sign = 1;

    if (!p_text) {
        return 0;
    }

    while (*p_text && *p_text <= ' ') {
        p_text++;
    }
    if (*p_text == '-') {
        sign = -1;
        p_text++;
    }
    while (*p_text >= '0' && *p_text <= '9') {
        value = value * 10 + *p_text++ - '0';
    }

    return sign * value;
}

// the file name behind the last '\' or ':', the end of p_path if that name has no extension
// FUNCTION: RCRACERS 0x0043c880
const char* GetFileName(const char* p_path)
{
    const char* name = FindLast(p_path, '\\');

    if (!name) {
        name = FindLast(p_path, ':');
    }
    if (name && FindChar(name, '.')) {
        return name + 1;
    }
    if (!name && FindChar(p_path, '.')) {
        return p_path;
    }

    return p_path + StringLength(p_path);
}
