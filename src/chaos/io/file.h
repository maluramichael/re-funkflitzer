#ifndef FILE_H
#define FILE_H

// a file opened for reading or writing, or a part of one, SIZE 0x1c
class File {
public:
    File();
    ~File();
    bool Open(const char* p_path, int p_mode); // 1 = write, 2 = open or create, 4 = create
    bool Close();
    int GetSize();
    int Read(void* p_buffer, int p_length);
    int Write(const void* p_buffer, int p_length);
    int Seek(int p_offset, int p_origin);
    int TakeErrors();
    void SetRange(int p_counted, int p_start, int p_length);

    void CountError(bool p_failed)
    {
        if (p_failed) {
            m_errors++;
        }
    }

    void* m_handle;          // 0x00
    unsigned char m_open;    // 0x04
    int m_mode;              // 0x08
    int m_errors;            // 0x0c
    unsigned char m_ranged;  // 0x10, a part of a file whose handle belongs to someone else
    char m_counted;          // 0x11
    int m_start;             // 0x14
    int m_length;            // 0x18
};

bool FileExists(const char* p_path);
bool RemoveFile(const char* p_path);

// free bytes on the drive, -1 on failure, capped at 0x7fffffff; 0 = current drive
int DiskFreeSpace(char p_drive);

#endif
