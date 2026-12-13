#ifndef CLIPBOARD_H
#define CLIPBOARD_H

#include "chaos/io/bfile.h"

#include <stdio.h>

// a chunk file that goes through the clipboard: it is written to a temporary file and copied there
// when closed. Names invented. SIZE 0xa0
class TBClipboard : public TBBFile {
public:
    bool Open(const char* p_format, const char* p_mode); // 0x43fa30
    int Close();                                         // 0x43fbe0

    unsigned char m_writing; // 0x48, the clipboard is filled on Close
    char m_format[0x50];     // 0x49, "Text" or the name of an own format
    FILE* m_textFile;        // 0x9c, also put on the clipboard as text
};

#endif
