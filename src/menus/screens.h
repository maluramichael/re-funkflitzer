#ifndef SCREENS_H
#define SCREENS_H

#include "menus/widgets.h"

// the screens of the menus and their handlers, names invented

// options.cpp
void __fastcall OpenSoundPrefs();                          // 0x42def0
void __fastcall OpenGraphicsPrefs();                       // 0x42e170
void __fastcall SetupSoundPrefs(TBInterface* p_page);      // 0x42dcd0, not rebuilt yet
void __fastcall SetupGraphicsPrefs(TBInterface* p_page);   // 0x42df10
void __fastcall OpenControlPrefs();                        // 0x42aeb0, not rebuilt yet
void __fastcall OpenRacePrefs();                           // 0x42dcb0, not rebuilt yet
// the settings in use, not rebuilt yet
void __fastcall LoadCurrentSettings();                     // 0x42d740
void __fastcall SaveCurrentSettings();                     // 0x42d750
void __fastcall ResetCurrentSettings();                    // 0x42d760
void __fastcall ApplyCurrentSettings();                    // 0x42d770

// results.cpp
struct Settings;
void __fastcall ApplySoundSettings(Settings* p_settings);  // 0x42f040, p_settings is unused
void __fastcall ShowRaceResults();                         // 0x42f720

// racesetup.cpp
void __fastcall OpenRaceSetup();                           // 0x42fcf0

// intro.cpp
unsigned char __fastcall ShowIntro();                      // 0x42fe30

// not rebuilt yet
int __fastcall ApplyResolution(int p_resolution);          // 0x42b490
void __fastcall UpdateMusicVolume();                       // 0x40c820
bool __fastcall ApplyMusicVolume(int p_unused);            // 0x40c7d0
bool PlayResultMusic();                                    // 0x40c950
void __fastcall ShowTrackSelection();                      // 0x430030

#endif
