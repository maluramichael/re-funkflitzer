// the players: their files "player\<name>.dat" and the list of names in the .ini of the game
#include "chaos/io/file.h"
#include "chaos/io/inifile.h"
#include "sim/players.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

extern IniFile g_gameIni;

// GLOBAL: RCRACERS 0x0046b27c
HANDLE g_findPlayer = INVALID_HANDLE_VALUE;

// GLOBAL: RCRACERS 0x010da6e0
WIN32_FIND_DATAA g_findData;

// GLOBAL: RCRACERS 0x010da820
char g_playerKey[0x14];

// GLOBAL: RCRACERS 0x010da834
char g_playerFile[0x104];

inline int Limit(int p_value, int p_min, int p_max)
{
    return p_value >= p_max ? p_max : p_value <= p_min ? p_min : p_value;
}

// removes the blanks at both ends
inline void Trim(char* p_text)
{
    if (*p_text == ' ') {
        char* from = p_text;

        while (*from == ' ') {
            from++;
        }

        char* to = p_text;

        while (*from) {
            *to++ = *from++;
        }

        *to = 0;
    }

    int length = strlen(p_text);

    while (length > 0 && p_text[length - 1] == ' ') {
        p_text[--length] = 0;
    }
}

// FUNCTION: RCRACERS 0x0042e190
char* __fastcall GetPlayerKey(int p_number)
{
    _snprintf(g_playerKey, sizeof(g_playerKey), "Player%d", p_number);
    return g_playerKey;
}

// FUNCTION: RCRACERS 0x0042e1b0
void Profile::SetDefaultName(int p_number)
{
    if (p_number) {
        _snprintf(m_name, 11, "Spieler%d", p_number);
    } else {
        _snprintf(m_name, 11, "Spieler");
    }
}

// FUNCTION: RCRACERS 0x0042e1e0
char* __fastcall GetPlayerFile(const char* p_name)
{
    char name[0x50];
    strcpy(name, p_name);

    for (char* c = name; *c; c++) {
        if (!isalnum(*c)) {
            *c = '_';
        }
    }

    sprintf(g_playerFile, "player\\%s.dat", name);
    return g_playerFile;
}

// FUNCTION: RCRACERS 0x0042e260
bool __fastcall DeletePlayer(const char* p_name)
{
    return RemoveFile(GetPlayerFile(p_name));
}

// FUNCTION: RCRACERS 0x0042e270
bool Profile::Read(const char* p_name)
{
    memset(this, 0, sizeof(*this));
    m_car = 2;

    for (int i = 0; i < 4; i++) {
        m_colors[i] = 1;
    }

    memcpy(m_name, p_name, 11);
    bool result = 0;
    File file;

    if (file.Open(GetPlayerFile(p_name), 0)) {
        int version;
        file.Read(&version, sizeof(version));

        if (version == 0x57) {
            file.Read(this, sizeof(*this));
            m_car = Limit(m_car, 1, 4);

            for (int j = 0; j < 4; j++) {
                m_colors[j] = Limit(m_colors[j], 1, 6);
            }

            result = 1;
        }

        file.Close();
    }

    return result;
}

// FUNCTION: RCRACERS 0x0042e3a0
bool __fastcall FindFirstPlayer(Profile* p_profile)
{
    g_findPlayer = FindFirstFileA("player\\*.dat", &g_findData);

    if (g_findPlayer != INVALID_HANDLE_VALUE) {
        do {
            if (strcmp(g_findData.cFileName, ".") && strcmp(g_findData.cFileName, "..")) {
                char name[0x100];
                _splitpath(g_findData.cFileName, 0, 0, name, 0);

                if (p_profile->Read(name)) {
                    return 1;
                }
            }
        } while (FindNextFileA(g_findPlayer, &g_findData));

        FindClose(g_findPlayer);
    }

    g_findPlayer = INVALID_HANDLE_VALUE;
    return 0;
}

// FUNCTION: RCRACERS 0x0042e4c0
bool __fastcall FindNextPlayer(Profile* p_profile)
{
    if (g_findPlayer != INVALID_HANDLE_VALUE) {
        while (FindNextFileA(g_findPlayer, &g_findData)) {
            if (strcmp(g_findData.cFileName, ".") && strcmp(g_findData.cFileName, "..")) {
                char name[0x100];
                _splitpath(g_findData.cFileName, 0, 0, name, 0);

                if (p_profile->Read(name)) {
                    return 1;
                }
            }
        }

        FindClose(g_findPlayer);
    }

    g_findPlayer = INVALID_HANDLE_VALUE;
    return 0;
}

// FUNCTION: RCRACERS 0x0042e5e0
void Profile::Load(int p_number)
{
    char name[12];

    if (g_gameIni.GetString("Player", GetPlayerKey(p_number), name, 11, "") <= 0) {
        m_name[0] = 0;
    }

    Read(name);
}

// FUNCTION: RCRACERS 0x0042e630
void Profile::Save(int p_number)
{
    File file;
    CreateDirectoryA("player", 0);

    const char* path = GetPlayerFile(m_name);
    if (file.Open(path, 7)) {
        int version = 0x57;
        file.Write(&version, sizeof(version));
        file.Write(this, sizeof(*this));
        file.Close();
    }
}

// FUNCTION: RCRACERS 0x0042e6e0
bool Profile::IsNameUsed(unsigned int p_number, const char* p_name)
{
    char file[0x104];
    strcpy(file, GetPlayerFile(p_name));

    for (unsigned int i = 1; i < p_number; i++) {
        char name[0x14];

        if (g_gameIni.GetString("Player", GetPlayerKey(i), name, sizeof(name), "") > 0
            && _stricmp(GetPlayerFile(name), file) == 0) {
            return 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0042e790
bool Profile::Register(unsigned int p_number)
{
    Trim(m_name);

    if (!*m_name) {
        SetDefaultName(p_number);
    }

    if (IsNameUsed(p_number, m_name)) {
        return 0;
    }

    g_gameIni.WriteString("Player", GetPlayerKey(p_number), m_name);
    g_gameIni.Flush();
    return 1;
}
