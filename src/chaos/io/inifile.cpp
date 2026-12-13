#include "chaos/io/inifile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// SYNTHETIC: RCRACERS 0x0044dc50
// $E2

// SYNTHETIC: RCRACERS 0x0044dc60
// $E1

// GLOBAL: RCRACERS 0x010f4c80
IniFile g_gameIni(0);

// FUNCTION: RCRACERS 0x0044dc70
IniFile::IniFile(const char* p_name)
{
    m_loaded = 0;
    m_name = p_name;
    Load();
}

// FUNCTION: RCRACERS 0x0044dc90
void IniFile::Load()
{
    if (!m_loaded) {
        BuildPath(m_path, m_name, ".INI");
        m_loaded = 1;
    }
}

// FUNCTION: RCRACERS 0x0044dcb0
char* BuildPath(char* p_dest, const char* p_name, const char* p_extension)
{
    char drive[_MAX_DRIVE];
    char dir[_MAX_DIR];
    char name[_MAX_FNAME];
    char extension[_MAX_EXT];

    *p_dest = 0;
    GetModuleFileNameA(NULL, p_dest, MAX_PATH);
    _splitpath(p_dest, drive, dir, name, NULL);

    if (p_name) {
        _splitpath(p_name, NULL, NULL, name, extension);
    }

    if (p_extension) {
        strncpy(extension, p_extension, _MAX_EXT);
    }

    _makepath(p_dest, drive, dir, name, extension);
    return p_dest;
}

// FUNCTION: RCRACERS 0x0044dd60
int IniFile::GetInt(const char* p_section, const char* p_key, int p_default)
{
    return LoadProfileInt(p_section, p_key, p_default, m_path);
}

// FUNCTION: RCRACERS 0x0044dd80
bool IniFile::WriteInt(const char* p_section, const char* p_key, int p_value)
{
    return SaveProfileInt(p_section, p_key, p_value, m_path);
}

// FUNCTION: RCRACERS 0x0044dda0
float IniFile::GetFloat(const char* p_section, const char* p_key, float p_default)
{
    char defaultText[40];
    char text[40];

    sprintf(defaultText, "%f", p_default);
    GetPrivateProfileStringA(p_section, p_key, defaultText, text, sizeof(text), m_path);
    return (float)atof(text);
}

// FUNCTION: RCRACERS 0x0044de00
int IniFile::GetString(const char* p_section, const char* p_key, char* p_dest, unsigned int p_size,
                        const char* p_default)
{
    return GetPrivateProfileStringA(p_section, p_key, p_default, p_dest, p_size, m_path);
}

// FUNCTION: RCRACERS 0x0044de30
bool IniFile::WriteString(const char* p_section, const char* p_key, const char* p_value)
{
    return SaveProfileString(p_section, p_key, p_value, m_path);
}

// FUNCTION: RCRACERS 0x0044de50
void IniFile::Flush()
{
    WritePrivateProfileStringA(NULL, NULL, NULL, m_path);
}
