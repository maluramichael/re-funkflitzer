#ifndef UTIL_STRING_H
#define UTIL_STRING_H

char* CopyString(char* p_dest, const char* p_source);
int StringLength(const char* p_text);
// like stricmp with null checks
int CompareNoCase(const char* p_a, const char* p_b);

#endif
