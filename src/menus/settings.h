#ifndef SETTINGS_H
#define SETTINGS_H

// The options as they lie in memory from 0x10da938 on. The rest of the game reads them as single
// globals, only loading and saving take them as one block.
struct Settings {
    int m_engineVolume;        // 0x00
    int m_soundVolume;         // 0x04
    int m_musicVolume;         // 0x08
    int m_announcerVolume;     // 0x0c
    int m_ambient;             // 0x10
    int m_textures;            // 0x14
    int m_particles;           // 0x18
    int m_forceFeedback;       // 0x1c
    int m_gamePad;             // 0x20
    int m_gamma;               // 0x24
    int m_resolution;          // 0x28
    int m_flipView;            // 0x2c
    int m_powerUps;            // 0x30
    int m_physicsMode;         // 0x34
    int m_raceType;            // 0x38
    int m_raceLength;          // 0x3c
    int m_computerVehicle;     // 0x40
    int m_computerOpponents;   // 0x44
    int m_computerOpponentsM;  // 0x48
    int m_showNames;           // 0x4c
    int m_showMap;             // 0x50
    int m_showVehicleInfo;     // 0x54
    int m_showPhysicsInfo;     // 0x58
    int m_showControlInfo;     // 0x5c
    int m_showCollisionInfo;   // 0x60
    int m_showBoundaryGrid;    // 0x64
    int m_showHeightGrid;      // 0x68
    int m_showTransponderGrid; // 0x6c
    char m_webSite[0x104];     // 0x70
};

bool __fastcall LoadSettings(Settings* p_settings);
bool __fastcall SaveSettings(Settings* p_settings);
void __fastcall SetDefaultSettings(Settings* p_settings);

#endif
