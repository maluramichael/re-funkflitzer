#ifndef FILE_H
#define FILE_H

// a file opened for reading or writing, SIZE 0x1c
class File {
public:
    File();
    ~File();
    bool Open(const char* p_path, int p_mode);
    void Close();

    void* m_handle;       // 0x00
    unsigned char m_open; // 0x04
    char m_unk0x05[0x17];
};

#endif
