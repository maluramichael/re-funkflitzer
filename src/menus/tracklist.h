#ifndef TRACKLIST_H
#define TRACKLIST_H

struct ScriptInfo;
struct Unk0x0046ff80;

// the tracks of a cup, saved in a section of the .ini of the game; menus/TrackList.cpp
struct TrackList {
    TrackList(const char* p_name, int p_capacity);     // 0x430f10
    int Find(const char* p_name);                      // 0x430f40, -1 = not in it
    void Clear();                                      // 0x430f90
    bool Add(const char* p_name);                      // 0x430fa0
    bool Add(const ScriptInfo* p_info);                // 0x431040
    int Load();                                        // 0x4310c0, the names from the .ini
    int Save(const char** p_names);                    // 0x431130
    bool Update(const ScriptInfo* p_info);             // 0x4311a0, of a track known by name only
    int GetCount();                                    // 0x431210
    ScriptInfo* Get(int p_index);                      // 0x431220
    bool Select(ScriptInfo* p_tracks, int* p_count);   // 0x431240, the tracks that are there
    bool Has(int p_index);                             // 0x4312c0, read from its file
    void Shuffle();                                    // 0x4312f0, four tracks of the super cup

    char m_name[0x14];      // 0x00, the section
    ScriptInfo* m_tracks;   // 0x14
    int m_capacity;         // 0x18
    int m_count;            // 0x1c
};

extern TrackList g_amateurTracks; // 0x10daca0
extern TrackList g_proTracks;     // 0x10dac80
extern TrackList g_superTracks;   // 0x10dad00
extern TrackList g_randomTracks;  // 0x10dad20

// the screens of the menus, the handlers and setups are not rebuilt yet; names invented
typedef int(__fastcall* MenuHandler)(int p_id, int p_value);
typedef void(__fastcall* MenuSetup)();

void __fastcall OpenMenu(const char* p_file, MenuHandler p_handler, MenuSetup p_setup,
                         Unk0x0046ff80* p_window); // 0x4027a0
void __fastcall OpenDialog(const char* p_file, MenuHandler p_handler, MenuSetup p_setup,
                           Unk0x0046ff80* p_window); // 0x402960

int __fastcall OnHeatResults(int p_id, int p_value);       // 0x42c320
void __fastcall SetupHeatResults(class TBInterface* p_page);       // 0x42bcd0
int __fastcall OnQualifyingResults(int p_id, int p_value); // 0x42cec0
void __fastcall SetupQualifyingResults(class TBInterface* p_page);  // 0x42c8d0
int __fastcall OnContinueDialog(int p_id, int p_value);    // 0x4288b0
void __fastcall SetupContinueDialog();                     // 0x428820

const char* __fastcall GetCupName(int p_cup); // 0x430ef0, 1 to 8
void __fastcall UpdateMenu(void* p_menu);     // 0x405100

#endif
