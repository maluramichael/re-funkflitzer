#ifndef LZO_H
#define LZO_H

// The two entry points of the statically linked LZO library the game uses.
int lzo1x_decompress(const unsigned char* p_src, unsigned int p_srcLength, unsigned char* p_dst,
                     unsigned int* p_dstLength, void* p_work);
int lzo_init();

#endif
