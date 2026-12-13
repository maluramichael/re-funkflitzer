#ifndef MEMORY_H
#define MEMORY_H

// malloc with flags, 1 = zeroed
void* __fastcall AllocMemory(unsigned int p_size, unsigned int p_flags);
// free, 0 is ignored
void __fastcall FreeMemory(void* p_data);

#endif
