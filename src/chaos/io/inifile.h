#ifndef INIFILE_H
#define INIFILE_H

// an .ini file next to the EXE, SIZE 0x10c
class IniFile {
public:
    IniFile(const char* p_name);
    void Load();
    int GetInt(const char* p_section, const char* p_key, int p_default);
    bool WriteInt(const char* p_section, const char* p_key, int p_value);
    float GetFloat(const char* p_section, const char* p_key, float p_default);
    void GetString(const char* p_section, const char* p_key, char* p_dest, unsigned int p_size,
                   const char* p_default);
    bool WriteString(const char* p_section, const char* p_key, const char* p_value);
    void Flush();

    unsigned char m_loaded; // 0x00
    const char* m_name;     // 0x04, 0 = name of the EXE
    char m_path[0x104];     // 0x08
};

// directory of the EXE plus p_name and p_extension, either may be 0
char* BuildPath(char* p_dest, const char* p_name, const char* p_extension);

// profile functions of the game, not rebuilt yet
int __fastcall LoadProfileInt(const char* p_section, const char* p_key, int p_default, const char* p_path);
bool __fastcall SaveProfileInt(const char* p_section, const char* p_key, int p_value, const char* p_path);
bool __fastcall SaveProfileString(const char* p_section, const char* p_key, const char* p_value, const char* p_path);

#endif
