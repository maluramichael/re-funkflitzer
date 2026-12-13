#ifndef BFILE_H
#define BFILE_H

// Stream of the library, not rebuilt yet; SIZE 0x1c
class TBFile {
public:
    TBFile();
    ~TBFile();
    virtual bool FindChunk(const char* p_tag, int p_index);

    bool Open(const char* p_path, const char* p_mode);
    void Close();
    unsigned int Read(void* p_buffer, unsigned int p_length);
    int Seek(int p_offset, int p_origin);
    int ReadString(char* p_buffer, int p_size);
    // reads a block that may be compressed, *p_dest is allocated if it is 0
    unsigned int ReadPacked(unsigned char** p_dest, unsigned int p_capacity, bool p_mayBeStored);
    unsigned int Write(const void* p_buffer, unsigned int p_length);

    char m_unk0x04[0x18];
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
