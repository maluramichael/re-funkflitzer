// chunk files on the clipboard
// NO-EH (the original has no unwind tables here)
#include "chaos/io/clipboard.h"
#include "chaos/io/directory.h"
#include "chaos/io/path.h"
#include "util/string.h"

#include <string.h>
#include <windows.h>

char* __fastcall FindCharNoCase(const char* p_text, char p_char);  // 0x43c7a0, 0 = not in it
char* __fastcall FindLast(const char* p_text, char p_char);        // 0x43c800, 0 = not in it
char* CopyStringN(char* p_dest, const char* p_source, int p_size); // 0x43c630

// TBFile writing text, chaos/graph/fontlib.h has the same
extern HWND g_window; // 0x10dbefc

// FUNCTION: RCRACERS 0x0043fa30
bool TBClipboard::Open(const char* p_format, const char* p_mode)
{
    if (!p_mode) {
        return 0;
    }

    char directory[300];
    GetTempPathA(sizeof(directory), directory);
    char* path = GetFullPath(directory, "Toolbox.cbd");

    m_writing = !FindCharNoCase(p_mode, 'r');
    m_textFile = 0;
    memset(m_format, 0, sizeof(m_format));
    CopyStringN(m_format, p_format, sizeof(m_format) - 1);

    if (!m_writing) {
        if (!OpenClipboard(g_window)) {
            return 0;
        }

        UINT format = !CompareNoCase(m_format, "Text") ? CF_TEXT : RegisterClipboardFormatA(m_format);
        HANDLE data = GetClipboardData(format);
        unsigned int* bytes = 0;

        if (data) {
            bytes = (unsigned int*) GlobalLock(data);
        }

        if (!bytes) {
            CloseClipboard();
            return 0;
        }

        TBFile file;

        if (!file.Open(path, "wb")) {
            GlobalUnlock(data);
            CloseClipboard();
            return 0;
        }

        if (format == CF_TEXT) {
            file.WriteString((char*) bytes, 0);
        }
        else {
            file.Write(bytes + 1, *bytes);
        }

        file.Close();
        GlobalUnlock(data);
        CloseClipboard();
    }

    return TBFile::Open(path, p_mode);
}

// FUNCTION: RCRACERS 0x0043fbe0
int TBClipboard::Close()
{
    TBFile file;
    int result = TBFile::Close();

    char directory[300];
    GetTempPathA(sizeof(directory), directory);
    char* path = GetFullPath(directory, "Toolbox.cbd");

    if (m_writing) {
        if (!OpenClipboard(g_window)) {
            return -1;
        }

        if (!file.Open(path, "rb")) {
            CloseClipboard();
            return -1;
        }

        file.Seek(0, 2);
        int size = file.Tell();
        file.Seek(0, 0);
        HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, size + 4);
        unsigned char* bytes;

        if (!data) {
            CloseClipboard();
            return -1;
        }

        if (!(bytes = (unsigned char*) GlobalLock(data))) {
            CloseClipboard();
            return -1;
        }

        UINT format = !CompareNoCase(m_format, "Text") ? CF_TEXT : RegisterClipboardFormatA(m_format);

        if (format == CF_TEXT) {
            file.Read(bytes, size);
        }
        else {
            *(unsigned int*) bytes = file.Read(bytes + 4, size);
        }

        file.Close();
        GlobalUnlock(data);
        EmptyClipboard();
        SetClipboardData(format, data);
        RemoveDirectoryPath(path);

        if (m_textFile) {
            fputc(0, m_textFile);
            fclose(m_textFile);
            m_textFile = 0;
            CopyString(FindLast(path, '.'), ".cbt");

            if (file.Open(path, "rb")) {
                file.Seek(0, 2);
                int length = file.Tell();
                file.Seek(0, 0);
                HGLOBAL text = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, length);
                void* chars;

                if (text && (chars = GlobalLock(text))) {
                    file.Read(chars, length);
                    file.Close();
                    GlobalUnlock(text);
                    SetClipboardData(CF_TEXT, text);
                }
            }
        }

        CloseClipboard();
    }

    RemoveDirectoryPath(path);
    return result;
}
