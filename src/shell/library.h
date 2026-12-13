#ifndef SHELL_LIBRARY_H
#define SHELL_LIBRARY_H

// functions of the program and its library that the shell calls and that are not rebuilt yet,
// names invented

#include <windows.h>

class TBPalette;

// more methods of g_unk0x0046ff80; declared here, sim/track.cpp reacts to additions in track.h
struct TrackScreen {
    int Unk0x00409be0();
    void Unk0x00409de0(TBPalette* p_palette);
};

struct Unk0x0046ff70 {
    void Init();     // 0x406540
    void Shutdown(); // 0x406740
};

void SetupAbout();                                                // 0x401000
void StartMusicSystem();                                          // 0x40c790
void StopMusicSystem();                                           // 0x40c7b0
void __fastcall PlayMusicTrack(int p_track);                          // 0x40c8c0
void CloseNetworkRace();                                          // 0x40c8a0
void UpdateMusic();                                               // 0x40c960
void InitSound();                                                 // 0x40c990
void ShutdownSound();                                             // 0x40c9c0
void UpdateSound();                                               // 0x40cd70
void UpdateNetwork();                                             // 0x409660
void InitNetwork();                                               // 0x412b80
void ShutdownNetwork();                                           // 0x412ee0
void PlayIntroVideo();                                            // 0x405080
unsigned char IsDemo();                                           // 0x430820
void __fastcall UpdateDialogs(int p_unk);                         // 0x433000
void InitProfiles();                                              // 0x4313b0
void StartLoading();                                              // 0x430000
void InitPalette();                                               // 0x42b560
void ExitWithoutStart();                                          // 0x42bca0
void __fastcall LoadVersion(const char* p_path, int p_index);     // 0x43b460
int __fastcall IsAlreadyRunning(const char* p_name);              // 0x436d70
void FreeGui();                                                   // 0x406510
void __fastcall ApplyPalette(TBPalette* p_palette, int p_update); // 0x43a680
int __cdecl GetCpuType(int p_unk);                                // 0x432c3d
void HideMenu();                                                  // 0x405570
void RefreshMenu();                                               // 0x4056a0
LRESULT __stdcall LibraryDialogProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x437f10

#endif
