// the lists of tracks of the cups and their names
#include "menus/tracklist.h"

#include "chaos/io/inifile.h"
#include "chaos/common.h"
#include "chaos/misc/random.h"
#include "shell/library.h"
#include "sim/script.h"
#include "sim/track.h"

#include <stdio.h>
#include <string.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\menus\\TrackList.cpp"

extern IniFile g_gameIni;

void __fastcall OnTrackInfo(int p_number, const ScriptInfo* p_info, void* p_param);

// the track of the command line
// GLOBAL: RCRACERS 0x010dacc0
// g_commandLineTracks
TrackList g_commandLineTracks("ArgTrack", 1);

// GLOBAL: RCRACERS 0x010daca0
// g_amateurTracks
TrackList g_amateurTracks("Circuit1", 10);

// GLOBAL: RCRACERS 0x010dac80
// g_proTracks
TrackList g_proTracks("Circuit2", 10);

// GLOBAL: RCRACERS 0x010dad00
// g_superTracks
TrackList g_superTracks("SuperCircuit", 10);

// GLOBAL: RCRACERS 0x010dad20
// g_randomTracks
TrackList g_randomTracks("ShuffleCircuit", 10);

// GLOBAL: RCRACERS 0x010dace0
// g_allTracks
TrackList g_allTracks("AllTracks", 10);

void __fastcall AddTrack(int p_number, const ScriptInfo* p_info, void* p_param);

// the cups of a game without an .ini
// GLOBAL: RCRACERS 0x0046b5b8
const char* g_amateurTrackNames[5] = {"FROGPOND", "UNDERCON", "HILLBILLY", "BACKYARD", 0};

// GLOBAL: RCRACERS 0x0046b5cc
const char* g_proTrackNames[5] = {"EXTREME", "MINIGOLF", "HAUNTED", "ULTIMATE", 0};

// the tracks of the game, the first eight are those of the cups
// GLOBAL: RCRACERS 0x0046b5e0
const char* g_trackNames[9] = {
    "FROGPOND", "UNDERCON", "HILLBILLY", "BACKYARD", "EXTREME", "MINIGOLF", "HAUNTED", "ULTIMATE", 0};

// GLOBAL: RCRACERS 0x0046b604
unsigned char g_profilesNotLoaded = 1;

// SYNTHETIC: RCRACERS 0x00430d90
// $E2

// SYNTHETIC: RCRACERS 0x00430da0
// $E1

// SYNTHETIC: RCRACERS 0x00430dc0
// $E5

// SYNTHETIC: RCRACERS 0x00430dd0
// $E4

// SYNTHETIC: RCRACERS 0x00430df0
// $E8

// SYNTHETIC: RCRACERS 0x00430e00
// $E7

// SYNTHETIC: RCRACERS 0x00430e20
// $E11

// SYNTHETIC: RCRACERS 0x00430e30
// $E10

// SYNTHETIC: RCRACERS 0x00430e50
// $E14

// SYNTHETIC: RCRACERS 0x00430e60
// $E13

// SYNTHETIC: RCRACERS 0x00430e80
// $E17

// SYNTHETIC: RCRACERS 0x00430e90
// $E16

// FUNCTION: RCRACERS 0x00430eb0
int GetTrackNumber(const char* p_name)
{
    for (int i = 0; i < 9; i++) {
        if (_stricmp(g_trackNames[i], p_name) == 0) {
            return i + 1;
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00430ef0
const char* __fastcall GetCupName(int p_cup)
{
    if (p_cup > 0 && p_cup < 9) {
        return g_trackNames[p_cup - 1];
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00430f10
TrackList::TrackList(const char* p_name, int p_capacity)
{
    strncpy(m_name, p_name, sizeof(m_name));
    m_count = 0;
    m_tracks = 0;
    m_capacity = p_capacity;
}

// FUNCTION: RCRACERS 0x00430f40
int TrackList::Find(const char* p_name)
{
    if (p_name) {
        for (int i = 0; i < m_count; i++) {
            if (_stricmp(m_tracks[i].m_name, p_name) == 0) {
                return i;
            }
        }
    }

    return -1;
}

// FUNCTION: RCRACERS 0x00430f90
void TrackList::Clear()
{
    m_count = 0;
}

// FUNCTION: RCRACERS 0x00430fa0
bool TrackList::Add(const char* p_name)
{
    if (m_count < m_capacity) {
        if (!m_tracks) {
            m_tracks = new ScriptInfo[m_capacity];

            if (!m_tracks) {
                Assert(SOURCE_FILE, 107, "out of memory", 1);
            }
        }

        memset(&m_tracks[m_count], 0, sizeof(ScriptInfo));
        strncpy(m_tracks[m_count].m_name, p_name, sizeof(m_tracks->m_name));
        m_count++;
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00431040
bool TrackList::Add(const ScriptInfo* p_info)
{
    if (m_count < m_capacity) {
        if (!m_tracks) {
            m_tracks = new ScriptInfo[m_capacity];

            if (!m_tracks) {
                Assert(SOURCE_FILE, 124, "out of memory", 1);
            }
        }

        m_tracks[m_count] = *p_info;
        m_count++;
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004310c0
int TrackList::Load()
{
    m_count = 0;

    for (int i = 0; i < m_capacity; i++) {
        char key[20];
        char name[20];
        _snprintf(key, sizeof(key), "Track%d", i + 1);

        if (g_gameIni.GetString(m_name, key, name, sizeof(name), "") > 0) {
            Add(name);
        }
    }

    return m_count;
}

// FUNCTION: RCRACERS 0x00431130
int TrackList::Save(const char** p_names)
{
    m_count = 0;

    for (int i = 0; i < m_capacity; i++) {
        if (!p_names[i]) {
            break;
        }

        Add(p_names[i]);
        char key[20];
        _snprintf(key, sizeof(key), "Track%d", i + 1);
        g_gameIni.WriteString(m_name, key, p_names[i]);
    }

    return m_count;
}

// FUNCTION: RCRACERS 0x004311a0
bool TrackList::Update(const ScriptInfo* p_info)
{
    for (int i = 0; i < m_count; i++) {
        if (!Has(i) && _stricmp(m_tracks[i].m_name, p_info->m_name) == 0) {
            m_tracks[i] = *p_info;
        }
    }

    return 1;
}

// FUNCTION: RCRACERS 0x00431210
int TrackList::GetCount()
{
    return m_count;
}

// FUNCTION: RCRACERS 0x00431220
ScriptInfo* TrackList::Get(int p_index)
{
    return &m_tracks[p_index];
}

// FUNCTION: RCRACERS 0x00431240
bool TrackList::Select(ScriptInfo* p_tracks, int* p_count)
{
    *p_count = 0;

    for (int i = 0; i < m_count; i++) {
        if (Has(i)) {
            p_tracks[*p_count] = m_tracks[i];
            (*p_count)++;
        }
    }

    return *p_count > 0;
}

// FUNCTION: RCRACERS 0x004312c0
bool TrackList::Has(int p_index)
{
    if (p_index >= 0 && p_index < m_count && m_tracks[p_index].m_title[0]) {
        return 1;
    }

    return 0;
}

inline unsigned int RandomIndex(unsigned int p_count)
{
    return g_random.Step() % p_count;
}

// FUNCTION: RCRACERS 0x004312f0
void TrackList::Shuffle()
{
    Clear();

    if (g_superTracks.GetCount() >= 4) {
        while (GetCount() < 4) {
            ScriptInfo* info = g_superTracks.Get(RandomIndex(g_superTracks.GetCount()));

            if (Find(info->m_name) == -1) {
                Add(info);
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00431360
void ReadTrackInfos()
{
    FindTracks(OnTrackInfo, 0);
}

// FUNCTION: RCRACERS 0x00431370
void __fastcall OnTrackInfo(int p_number, const ScriptInfo* p_info, void* p_param)
{
    g_commandLineTracks.Update(p_info);
    g_amateurTracks.Update(p_info);
    g_proTracks.Update(p_info);
    g_superTracks.Update(p_info);
    g_allTracks.Update(p_info);
}

// reads the cups once, a cup missing in the .ini gets the tracks of the game
// FUNCTION: RCRACERS 0x004313b0
void InitProfiles()
{
    if (g_profilesNotLoaded) {
        g_profilesNotLoaded = 0;
        g_amateurTracks.Load();
        g_proTracks.Load();
        g_superTracks.Load();

        if (!g_amateurTracks.GetCount()) {
            g_amateurTracks.Save(g_amateurTrackNames);
        }

        if (!g_proTracks.GetCount()) {
            g_proTracks.Save(g_proTrackNames);
        }

        if (!g_superTracks.GetCount()) {
            g_superTracks.Save(g_trackNames);
        }

        FindTracks(AddTrack, 0);
        ReadTrackInfos();
    }
}

// FUNCTION: RCRACERS 0x00431450
void __fastcall AddTrack(int p_number, const ScriptInfo* p_info, void* p_param)
{
    g_allTracks.Add(p_info->m_name);
}
