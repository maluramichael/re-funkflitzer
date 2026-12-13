#ifndef BFILE_H
#define BFILE_H

// Stream of the library, over a file or a part of a volume (chaos/io/volume.cpp); SIZE 0x1c
// VTABLE: RCRACERS 0x00463694
class TBFile {
public:
    TBFile();
    ~TBFile();
    virtual bool FindChunk(const char* p_tag, int p_index);
    // only chunk files have them, names invented
    virtual bool BeginChunk(const char* p_tag);
    virtual bool EndChunk();

    bool Open(const char* p_path, const char* p_mode);
    int Close();
    unsigned int Read(void* p_buffer, unsigned int p_length);
    int Seek(int p_offset, int p_origin);
    int ReadString(char* p_buffer, int p_size);
    // reads a block that may be compressed, *p_dest is allocated if it is 0
    unsigned int ReadPacked(unsigned char** p_dest, unsigned int p_capacity, bool p_mayBeStored);
    unsigned int Write(const void* p_buffer, unsigned int p_length);
    // "volume|file"
    bool OpenVolumeFile(const char* p_path, const char* p_mode);
    int Tell();
    // with the terminating 0, at most p_size bytes unless p_size is 0
    unsigned int WriteString(const char* p_text, unsigned int p_size);

    int m_start;             // 0x04, of the part of a volume
    unsigned int m_size;     // 0x08, of that part, 0 = a whole file
    unsigned int m_position; // 0x0c, inside the part
    int m_unk0x10[2];        // 0x10
    struct _iobuf* m_file;   // 0x18
};

// stream over a file of chunks, SIZE 0x48
class TBBFile : public TBFile {
public:
    TBBFile();
    ~TBBFile();
    virtual bool FindChunk(const char* p_tag, int p_index);

    char m_unk0x1c[0x2c];
};

#endif
