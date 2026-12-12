#ifndef CHAOS_COMMON_H
#define CHAOS_COMMON_H

#include <stddef.h>

// Report p_message for the given source position, p_fatal != 0 ends the game.
void Assert(const char* p_file, int p_line, const char* p_message, unsigned char p_fatal);

// sprintf into a shared buffer
char* __cdecl Format(const char* p_format, ...);

// p_handler runs before Exit ends the process
void SetExitHandler(void (*p_handler)());
void Exit(int p_code);

#endif
