#ifndef VOLUME_H
#define VOLUME_H

// volumes of the library: packed files and directories that are searched for the files of the game,
// class name from the magic of the files, members and methods invented

#include <stdio.h>

// entry of a packed volume, found by the hash of its name
struct TBVolumeEntry {
    int m_hash;
    int m_offset;
};

// a packed file ("TBVolume") or a directory (without entries), SIZE 0x17c
class TBVolume {
public:
    TBVolume(int p_priority);
    ~TBVolume();
    void Insert();
    void Remove();
    // hash of the name as the entries keep it, the name itself goes to m_name
    int Hash(const char* p_name);
    // the file that has to be opened to read p_name
    const char* GetPath(const char* p_name);

    TBVolume* m_next;          // 0x00
    unsigned int m_priority;   // 0x04, the list is sorted by it, highest first
    unsigned short m_count;    // 0x08
    unsigned short m_version;  // 0x0a
    char m_path[300];          // 0x0c
    TBVolumeEntry* m_entries;  // 0x138, 0 for a directory
    unsigned char m_order[4];  // 0x13c, the characters of the name that make up the hash
    unsigned char m_key[0x18]; // 0x140, weights of the checksum
    FILE* m_file;              // 0x158
    int m_offset;              // 0x15c, of the entry found last
    int m_hash;                // 0x160
    char m_name[0x18];         // 0x164, of the entry searched last
};

// p_volume 0 = start of the list, p_skip: start behind p_volume
TBVolume* __fastcall FindVolume(const char* p_name, TBVolume* p_volume, unsigned char p_skip); // 0x43b310
bool __fastcall AddVolume(const char* p_path, int p_priority);                                 // 0x43af70
int __fastcall RemoveVolumes(int p_priority);                                                  // 0x43b1c0

#endif
