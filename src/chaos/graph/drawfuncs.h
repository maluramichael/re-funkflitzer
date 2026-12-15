#ifndef CHAOS_GRAPH_DRAWFUNCS_H
#define CHAOS_GRAPH_DRAWFUNCS_H

// The pixel loops that the tables in tbbuffer.cpp point to. Defined in the files named above each group.

// blit8.cpp
void __cdecl Blit8(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_sourceSkip,
                   int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8Empty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                        int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8EmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8Keyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                        int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8KeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8Stipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                          int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8StippleEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8StippleEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8StippleKeyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8StippleKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8StippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8Translated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                             int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8Xor(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_sourceSkip,
                      int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8XorStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                             int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8XorStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                       int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);
void __cdecl Blit8XorTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                int p_sourceSkip, int p_destSkip, int p_flags, int p_parity);

// blit8to16.cpp
void __cdecl Blit8To16EmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                      int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16MirroredEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16MirroredEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                              int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                              int p_parity);
void __cdecl Blit8To16MirroredKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                              int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                              int p_parity);
void __cdecl Blit8To16MirroredStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                      int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16MirroredStippleEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                           int p_parity);
void __cdecl Blit8To16MirroredStippleEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                                     int p_height, int p_sourceSkip, int p_destSkip,
                                                     unsigned int p_palette, int p_parity);
void __cdecl Blit8To16MirroredStippleKeyed(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                           int p_parity);
void __cdecl Blit8To16MirroredStippleKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                                     int p_height, int p_sourceSkip, int p_destSkip,
                                                     unsigned int p_palette, int p_parity);
void __cdecl Blit8To16MirroredStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                                int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                                int p_parity);
void __cdecl Blit8To16MirroredTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                         int p_parity);
void __cdecl Blit8To16MirroredXor(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16MirroredXorStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                         int p_parity);
void __cdecl Blit8To16MirroredXorStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                                   int p_height, int p_sourceSkip, int p_destSkip,
                                                   unsigned int p_palette, int p_parity);
void __cdecl Blit8To16MirroredXorTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                            int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                            int p_parity);
void __cdecl Blit8To16Stipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                              int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16StippleEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                   int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16StippleEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                             int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                             int p_parity);
void __cdecl Blit8To16StippleKeyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                   int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16StippleKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                             int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                             int p_parity);
void __cdecl Blit8To16StippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                        int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16Xor(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                          int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16XorStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                 int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);
void __cdecl Blit8To16XorStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_sourceSkip, int p_destSkip, unsigned int p_palette,
                                           int p_parity);
void __cdecl Blit8To16XorTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, unsigned int p_palette, int p_parity);

// copy16.cpp
void __cdecl BlitRect16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                        int p_sourceSkip, int p_destSkip, int p_mirror);
void __cdecl BlitRectBehind16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                              int p_sourceSkip, int p_destSkip, int p_mirror);
void __cdecl BlitRectBehind16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                  int p_sourceSkip, int p_destSkip, int p_mirror);
void __cdecl BlitRectKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                             int p_sourceSkip, int p_destSkip, int p_mirror);
void __cdecl CopyPaletteRect16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, const unsigned short* p_palette);
void __cdecl CopyPaletteRectBehind16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                     int p_sourceSkip, int p_destSkip, const unsigned short* p_palette);
void __cdecl CopyPaletteRectKeyed16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, const unsigned short* p_palette);
void __cdecl CopyPaletteRectTranslated16(unsigned short* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_sourceSkip, int p_destSkip,
                                         const unsigned short* p_palette);
void __cdecl CopyPaletteRectTranslatedKeyed16(unsigned short* p_dest, const unsigned char* p_source, int p_width,
                                              int p_height, int p_sourceSkip, int p_destSkip,
                                              const unsigned short* p_palette);
void __cdecl CopyRect16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                        int p_sourceSkip, int p_destSkip, int p_mirror);
void __cdecl CopyRectKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                             int p_sourceSkip, int p_destSkip, int p_mirror);
void __cdecl MirrorPaletteRect16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                 int p_sourceSkip, int p_destSkip, const unsigned short* p_palette);
void __cdecl MirrorPaletteRectKeyed16(unsigned short* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                      int p_sourceSkip, int p_destSkip, const unsigned short* p_palette);
void __cdecl StippleRect16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                           int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase);
void __cdecl StippleRect16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                               int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase);
void __cdecl StippleRectBehind16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                 int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase);
void __cdecl StippleRectBehind16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                     int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase);
void __cdecl StippleRectKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase);
void __cdecl StippleRectKeyed16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                    int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase);
void __cdecl StretchRect16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                           unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                           int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                           unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY, int p_mirror);
void __cdecl StretchRectBehind16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                 unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                 int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                 unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY, int p_mirror);
void __cdecl StretchRectKeyed16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY, int p_mirror);
void __cdecl StretchStippleRect16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                  unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                  int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                  unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY, int p_mirror,
                                  int p_phase);
void __cdecl StretchStippleRectBehind16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                        unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                        int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                        unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY,
                                        int p_mirror, int p_phase);
void __cdecl StretchStippleRectKeyed16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                       unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                       int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                       unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY,
                                       int p_mirror, int p_phase);
void __cdecl StretchXorRectKeyed16(const unsigned short* p_source, int p_sourcePitch, int p_unused0, int p_unused1,
                                   unsigned int p_sourceWidth, unsigned int p_sourceHeight, unsigned short* p_dest,
                                   int p_destSkip, int p_width, int p_height, unsigned int p_scaledWidth,
                                   unsigned int p_scaledHeight, unsigned int p_clipX, unsigned int p_clipY,
                                   int p_mirror);
void __cdecl StretchXorStippleRectKeyed16(const unsigned short* p_source, int p_sourcePitch, int p_unused0,
                                          int p_unused1, unsigned int p_sourceWidth, unsigned int p_sourceHeight,
                                          unsigned short* p_dest, int p_destSkip, int p_width, int p_height,
                                          unsigned int p_scaledWidth, unsigned int p_scaledHeight, unsigned int p_clipX,
                                          unsigned int p_clipY, int p_mirror, int p_phase);
void __cdecl XorBlitKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                            int p_sourceSkip, int p_destSkip, int p_mirror);
void __cdecl XorBlitKeyed16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                int p_sourceSkip, int p_destSkip, int p_mirror);
void __cdecl XorStippleRectKeyed16(unsigned short* p_dest, const unsigned short* p_source, int p_width, int p_height,
                                   int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase);
void __cdecl XorStippleRectKeyed16Copy(unsigned short* p_dest, const unsigned short* p_source, int p_width,
                                       int p_height, int p_sourceSkip, int p_destSkip, int p_mirror, int p_phase);

// fill.cpp
void __cdecl XorRect(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color);
void __cdecl XorRectEmpty(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color);
void __cdecl XorRectEmptyTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height,
                                    unsigned char p_color);
void __cdecl XorRectTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color);
void __cdecl XorStipple(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color,
                        unsigned char p_phase);
void __cdecl XorStippleEmpty(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color,
                             unsigned char p_phase);
void __cdecl XorStippleEmptyTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height,
                                       unsigned char p_color, unsigned char p_phase);
void __cdecl XorStippleTranslated(unsigned char* p_pixels, int p_skip, int p_width, int p_height, unsigned char p_color,
                                  unsigned char p_phase);

// fillrect.cpp
void __cdecl FillRect16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color);
void __cdecl FillRect8(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color);
void __cdecl FillRect8Empty(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color);
void __cdecl FillRect8EmptyTranslated(unsigned char* p_dest, int p_skip, int p_width, int p_height,
                                      unsigned char p_color);
void __cdecl FillRect8Translated(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color);
void __cdecl FillRectEmpty16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color);
void __cdecl FillStipple16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color,
                           unsigned char p_parity);
void __cdecl FillStipple8(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color,
                          unsigned char p_parity);
void __cdecl FillStipple8Empty(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color,
                               unsigned char p_parity);
void __cdecl FillStipple8EmptyTranslated(unsigned char* p_dest, int p_skip, int p_width, int p_height,
                                         unsigned char p_color, unsigned char p_parity);
void __cdecl FillStipple8Translated(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned char p_color,
                                    unsigned char p_parity);
void __cdecl FillStippleEmpty16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color,
                                unsigned char p_parity);
void __cdecl XorRect16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color);
void __cdecl XorRectEmpty16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color);
void __cdecl XorStipple16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color,
                          unsigned char p_parity);
void __cdecl XorStippleEmpty16(unsigned char* p_dest, int p_skip, int p_width, int p_height, unsigned short p_color,
                               unsigned char p_parity);

// rotate8.cpp
void __cdecl Rotate8(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_stepX,
                     int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8Empty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_stepX,
                          int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8Keyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_stepX,
                          int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8KeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8Translated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_stepX, int p_stepY, int p_destSkip, int p_parity);

// rotate8modes.cpp
void __cdecl Rotate8EmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                    int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8Stipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                            int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8StippleEmpty(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                 int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8StippleEmptyTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8StippleKeyed(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                 int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8StippleKeyedTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                           int p_height, int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8StippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                      int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8Xor(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height, int p_stepX,
                        int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8XorStipple(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                               int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8XorStippleTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width,
                                         int p_height, int p_stepX, int p_stepY, int p_destSkip, int p_parity);
void __cdecl Rotate8XorTranslated(unsigned char* p_dest, const unsigned char* p_source, int p_width, int p_height,
                                  int p_stepX, int p_stepY, int p_destSkip, int p_parity);

// rotatestretch8.cpp
void __cdecl RotateStretch8(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                            int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_lines,
                            int p_length, int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                            int p_mirrored, int p_parity);
void __cdecl RotateStretch8Empty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                 int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                 int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8EmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                           int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                           int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                           int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8Keyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                 int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                 int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8KeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                           int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                           int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                           int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8Stipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                   int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                   int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                   int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8StippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                        int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                        int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                        int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8StippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                  unsigned char* p_dest, int p_destSkip, int p_lines, int p_length,
                                                  int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                                                  int p_mirrored, int p_parity);
void __cdecl RotateStretch8StippleKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                        int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                        int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                        int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8StippleKeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                  unsigned char* p_dest, int p_destSkip, int p_lines, int p_length,
                                                  int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                                                  int p_mirrored, int p_parity);
void __cdecl RotateStretch8StippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                             int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                             unsigned char* p_dest, int p_destSkip, int p_lines, int p_length,
                                             int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                                             int p_mirrored, int p_parity);
void __cdecl RotateStretch8Translated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                      int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                      int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                      int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8Xor(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                               int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_lines,
                               int p_length, int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                               int p_mirrored, int p_parity);
void __cdecl RotateStretch8XorStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                      int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                      int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                      int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);
void __cdecl RotateStretch8XorStippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                unsigned char* p_dest, int p_destSkip, int p_lines, int p_length,
                                                int p_fullLength, int p_fullLines, int p_skipColumns, int p_skipRows,
                                                int p_mirrored, int p_parity);
void __cdecl RotateStretch8XorTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_lines, int p_length, int p_fullLength, int p_fullLines,
                                         int p_skipColumns, int p_skipRows, int p_mirrored, int p_parity);

// stretch8.cpp
void __cdecl Stretch8(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                      int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                      int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                      int p_flags, int p_parity);
void __cdecl Stretch8Empty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                           int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                           int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                           int p_flags, int p_parity);
void __cdecl Stretch8EmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                     int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                     int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                     int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags, int p_parity);
void __cdecl Stretch8Keyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                           int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                           int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                           int p_flags, int p_parity);
void __cdecl Stretch8KeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                     int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                     int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                     int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags, int p_parity);
void __cdecl Stretch8Stipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                             int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                             int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                             int p_flags, int p_parity);
void __cdecl Stretch8StippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                  int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                  int p_skipLeft, int p_skipTop, int p_flags, int p_parity);
void __cdecl Stretch8StippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                            int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                            unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                            int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                            int p_flags, int p_parity);
void __cdecl Stretch8StippleKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                  int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                  int p_skipLeft, int p_skipTop, int p_flags, int p_parity);
void __cdecl Stretch8StippleKeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                            int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                            unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                            int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                            int p_flags, int p_parity);
void __cdecl Stretch8StippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                       int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                       int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                       int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags, int p_parity);
void __cdecl Stretch8Translated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                                int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                                int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                int p_flags, int p_parity);
void __cdecl Stretch8Xor(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                         int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                         int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                         int p_flags, int p_parity);
void __cdecl Stretch8XorStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                                int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                                int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                int p_flags, int p_parity);
void __cdecl Stretch8XorStippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                          int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                          int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                          int p_fullDestHeight, int p_skipLeft, int p_skipTop, int p_flags,
                                          int p_parity);
void __cdecl Stretch8XorTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                   int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                   int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                   int p_skipLeft, int p_skipTop, int p_flags, int p_parity);

// stretch8to16.cpp
void __cdecl Stretch8To16(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                          int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                          int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                          unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16Empty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                               int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                               int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                               unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16EmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                         int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                         int p_parity);
void __cdecl Stretch8To16Keyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                               int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                               int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                               unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16KeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                         int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                         int p_parity);
void __cdecl Stretch8To16Mirrored(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                  int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                  int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                  int p_skipLeft, int p_skipTop, unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                       int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                       int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                       int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                       int p_parity);
void __cdecl Stretch8To16MirroredEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                 unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                 int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                 int p_skipTop, unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                       int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                       int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                       int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                       int p_parity);
void __cdecl Stretch8To16MirroredKeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                 unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                 int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                 int p_skipTop, unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                         int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                         int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                         int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                         int p_parity);
void __cdecl Stretch8To16MirroredStippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                              int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                              unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                              int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                              unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredStippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch,
                                                        int p_sourceWidth, int p_sourceHeight, int p_fullWidth,
                                                        int p_fullHeight, unsigned char* p_dest, int p_destSkip,
                                                        int p_width, int p_height, int p_fullDestWidth,
                                                        int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                                        unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredStippleKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                              int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                              unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                              int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                              unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredStippleKeyedTranslated(const unsigned char* p_source, int p_sourcePitch,
                                                        int p_sourceWidth, int p_sourceHeight, int p_fullWidth,
                                                        int p_fullHeight, unsigned char* p_dest, int p_destSkip,
                                                        int p_width, int p_height, int p_fullDestWidth,
                                                        int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                                        unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredStippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                   int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                   unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                   int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                   int p_skipTop, unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                            int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                            unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                            int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                            unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredXor(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                     int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                     int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                     int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                     int p_parity);
void __cdecl Stretch8To16MirroredXorStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                            int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                            unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                            int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                            unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredXorStippleTranslated(const unsigned char* p_source, int p_sourcePitch,
                                                      int p_sourceWidth, int p_sourceHeight, int p_fullWidth,
                                                      int p_fullHeight, unsigned char* p_dest, int p_destSkip,
                                                      int p_width, int p_height, int p_fullDestWidth,
                                                      int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                                      unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16MirroredXorTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                               int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                               unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                               int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                               unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16Stipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                 int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                 int p_destSkip, int p_width, int p_height, int p_fullDestWidth, int p_fullDestHeight,
                                 int p_skipLeft, int p_skipTop, unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16StippleEmpty(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                      int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                      int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                      int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                      int p_parity);
void __cdecl Stretch8To16StippleEmptyTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                int p_skipTop, unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16StippleKeyed(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                      int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                      int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                      int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                      int p_parity);
void __cdecl Stretch8To16StippleKeyedTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                                int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                                unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                                int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft,
                                                int p_skipTop, unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16StippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                           int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                           int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                           int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                           int p_parity);
void __cdecl Stretch8To16Translated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                    int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                    int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                    int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                    int p_parity);
void __cdecl Stretch8To16Xor(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth, int p_sourceHeight,
                             int p_fullWidth, int p_fullHeight, unsigned char* p_dest, int p_destSkip, int p_width,
                             int p_height, int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                             unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16XorStipple(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                    int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                    int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                    int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                    int p_parity);
void __cdecl Stretch8To16XorStippleTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                              int p_sourceHeight, int p_fullWidth, int p_fullHeight,
                                              unsigned char* p_dest, int p_destSkip, int p_width, int p_height,
                                              int p_fullDestWidth, int p_fullDestHeight, int p_skipLeft, int p_skipTop,
                                              unsigned int p_palette, int p_parity);
void __cdecl Stretch8To16XorTranslated(const unsigned char* p_source, int p_sourcePitch, int p_sourceWidth,
                                       int p_sourceHeight, int p_fullWidth, int p_fullHeight, unsigned char* p_dest,
                                       int p_destSkip, int p_width, int p_height, int p_fullDestWidth,
                                       int p_fullDestHeight, int p_skipLeft, int p_skipTop, unsigned int p_palette,
                                       int p_parity);

#endif
