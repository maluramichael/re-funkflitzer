#ifndef SCRIPT_H
#define SCRIPT_H

#include "chaos/misc/simbase.h"
#include "math/vector3.h"

// header of a .cs file, the ScriptHeader follows
struct ScriptFile {
    int m_magic;       // 0x00, 0xacacacac
    int m_version;     // 0x04, 0x27
    int m_unk0x08;     // 0x08
    int m_title;       // 0x0c, offset into the strings
    int m_description; // 0x10, offset into the strings
    int m_unk0x14;     // 0x14
};

// offsets from the start of this header; the counts are offsets of an int with the count
struct ScriptHeader {
    int m_variables;   // 0x00
    int m_parts;       // 0x04
    int m_unk0x2e38;   // 0x08
    int m_unk0x4888;   // 0x0c
    int m_unk0x10;     // 0x10
    int m_sprites;     // 0x14
    int m_unk0x4878;   // 0x18
    int m_collections; // 0x1c
    int m_unk0x20;     // 0x20
    int m_partCount;   // 0x24
    int m_count0x2e38; // 0x28
    int m_count0x4888; // 0x2c
    int m_unk0x30;     // 0x30
    int m_spriteCount; // 0x34
    int m_count0x4878; // 0x38
    int m_unk0x3c;     // 0x3c
    int m_start;       // 0x40, offset of the code run by Load
    int m_code;        // 0x44
    int m_expressions; // 0x48
    int m_strings;     // 0x4c
    int m_members;     // 0x50, of the collections
};

// a group of objects the scripts iterate over
struct ScriptCollection {
    int m_first; // 0x00, into the members
    int m_count; // 0x04
};

// a track in the selection menu, SIZE 0xf8
struct ScriptInfo {
    char m_name[0x0c];        // 0x00
    char m_title[0x20];       // 0x0c
    char m_description[0xc8]; // 0x2c
    int m_unk0xf4;            // 0xf4
};

// a function the scripts can call
typedef int (*ScriptFunction)(int p_count, int* p_values);

ScriptFunction GetScriptFunction(int p_index); // 0x40c070

bool IsScript(const ScriptFile* p_file);
bool ReadScriptInfo(const char* p_name, ScriptInfo* p_info);

// the game logic of a track, name from the RTTI of the original
// VTABLE: RCRACERS 0x00462de4
class Script : public SimObject {
public:
    Script();
    ~Script();
    virtual bool OnMessage(const Message& p_message); // 0x417ed0

    bool OnFrame(const Message& p_message); // 0x417f00
    void Release();
    void SetData(ScriptFile* p_file);
    bool Load();
    const char* GetTitle();
    // run the code from the word p_offset on
    void Run(int p_offset);
    Vector3* GetPoint(unsigned int p_reference);
    // one instruction, returns the next one, 0 ends the script
    unsigned short* Execute(unsigned short* p_code, unsigned short* p_end);
    int Evaluate(int p_offset); // 0x417e00
    // the properties 100 to 104
    int GetValue(int p_id);
    void SetValue(int p_id, int p_value);
    // the functions of the expressions, p_args[0] is the last one pushed
    int Call(unsigned short p_opcode, int* p_args);
    // one operator on the value stack, returns its new top
    int* Operate(unsigned short p_opcode, int* p_stack);

    int m_flags;             // 0x08
    ScriptFile* m_file;      // 0x0c
    char* m_base;            // 0x10
    ScriptHeader* m_header;  // 0x14
    int m_frames;            // 0x18
    int* m_variables;        // 0x1c
    unsigned short* m_code;  // 0x20
    int* m_members;          // 0x24
};

extern Script g_script; // 0x10d2e08

#endif
