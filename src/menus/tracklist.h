#ifndef TRACKLIST_H
#define TRACKLIST_H

struct ScriptInfo;
struct Unk0x0046ff80;

// the tracks of a cup, part of menus/TrackList.cpp; only what rebuilt code calls
struct TrackList {
    int Find(const char* p_name);                      // 0x430f40, -1 = not in it
    bool Select(ScriptInfo* p_tracks, int* p_count);   // 0x431240, the tracks that are there
    void Shuffle();                                    // 0x4312f0
    void Add(const char* p_name);                      // 0x430fa0
    ScriptInfo* Get(int p_index);                      // 0x431220
    bool Has(int p_index);                             // 0x4312c0

    char m_unk0x00[0x20];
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
