#ifndef LZ_H
#define LZ_H

// expands an LZ block to p_dest, at most p_capacity bytes; returns the number of bytes written
int __fastcall Decompress(const unsigned char* p_source, unsigned char* p_dest, int p_capacity);

#endif
