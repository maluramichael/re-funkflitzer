#ifndef NAMES_H
#define NAMES_H

class TBBFile;

// One name of a name table, followed by the name itself. The list heads of the tables are entries of
// the same kind with an empty name.
#pragma pack(push, 1)
struct NameEntry {
    NameEntry* m_next;     // 0x00, of a table: its first name
    unsigned int m_id;     // 0x04, of a table: its key
    unsigned char m_flags; // 0x08, 1 = start of a block, 2 = small, 4 = medium, 8 = single, 0x10 = table
    char m_unk0x09[3];
    char m_name[1]; // 0x0c
};
#pragma pack(pop)

int AddNameBlock(int p_tables, int p_small, int p_medium);
// the id of the name, a new one if p_id is 0
unsigned int AddName(unsigned int p_table, unsigned int p_id, const char* p_name);
int RemoveName(unsigned int p_table, unsigned int p_id, const char* p_name);
char* GetName(unsigned int p_table, unsigned int p_id);
unsigned int FindNameId(unsigned int p_table, const char* p_name);
int RemoveNames(unsigned int p_table);
int LoadNames(unsigned int p_table, TBBFile* p_file, const char* p_tag);
NameEntry* FindNameTable(unsigned int p_table);
NameEntry* FindName(unsigned int p_table, unsigned int p_id, const char* p_name);

#endif
