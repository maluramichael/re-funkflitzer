#include "chaos/graph/bmsave.h"

#include <stdio.h>
#include <windows.h>

// FUNCTION: RCRACERS 0x0044b740
void __fastcall SaveBmp(const char* p_path, const PaletteImage* p_image)
{
    if (p_image) {
        const unsigned char* bits = p_image->m_bits;
        const TBPalette* palette = p_image->m_palette;

        if (bits && palette) {
            int width = p_image->m_width;
            int height = p_image->m_height;
            BITMAPFILEHEADER header;
            BITMAPINFOHEADER info;
            RGBQUAD quads[256];

            for (int i = 0; i < 256; i++) {
                quads[i].rgbRed = palette->m_colors[i * 4];
                quads[i].rgbGreen = palette->m_colors[i * 4 + 1];
                quads[i].rgbBlue = palette->m_colors[i * 4 + 2];
                quads[i].rgbReserved = 0;
            }

            int size = height * width;
            info.biSize = sizeof(info);
            info.biWidth = width;
            info.biHeight = height;
            info.biPlanes = 1;
            info.biBitCount = 8;
            info.biCompression = 0;
            info.biSizeImage = size;
            info.biXPelsPerMeter = 0;
            info.biYPelsPerMeter = 0;
            info.biClrUsed = 256;
            info.biClrImportant = 256;

            header.bfType = 0x4d42;
            header.bfReserved1 = 0;
            header.bfReserved2 = 0;
            header.bfOffBits = 0x436;
            header.bfSize = size + 0x436;

            FILE* file = fopen(p_path, "wb");

            if (file) {
                fwrite(&header, sizeof(header), 1, file);
                fwrite(&info, sizeof(info), 1, file);
                fwrite(quads, sizeof(quads), 1, file);

                for (int y = height - 1; y >= 0; y--) {
                    fwrite(bits + y * width, 1, width, file);
                }

                fclose(file);
            }
        }
    }
}
