// the options in the .ini of the game
#include "menus/settings.h"

#include "chaos/common.h"
#include "chaos/input/controlmap.h"
#include "chaos/io/inifile.h"
#include "sim/controlfiles.h"
#include "sim/race.h"

#include <string.h>

extern IniFile g_gameIni;
extern Vehicles g_vehicles;

// GLOBAL: RCRACERS 0x010da938
Settings g_prefs;

// GLOBAL: RCRACERS 0x010daaac
int g_unk0x010daaac;

// GLOBAL: RCRACERS 0x010dac28
unsigned int g_unk0x010dac28;

// GLOBAL: RCRACERS 0x010dac2c
int g_unk0x010dac2c;

// the controls whose dead zone and range are in the .ini, 0 terminated
// GLOBAL: RCRACERS 0x00463574
extern const int g_tunedControls[4] = {1, 2, 3, 0};

// FUNCTION: RCRACERS 0x0042e830
bool __fastcall LoadSettings(Settings* p_settings)
{
    g_unk0x010daaac = g_gameIni.GetInt("Prefs", "Default", 0);

    if (!g_unk0x010daaac) {
        SetDefaultSettings(p_settings);
    }

    p_settings->m_engineVolume = g_gameIni.GetInt("Prefs", "EngineVolume", p_settings->m_engineVolume);
    p_settings->m_soundVolume = g_gameIni.GetInt("Prefs", "SoundVolume", p_settings->m_soundVolume);
    p_settings->m_musicVolume = g_gameIni.GetInt("Prefs", "MusicVolume", p_settings->m_musicVolume);
    p_settings->m_announcerVolume = g_gameIni.GetInt("Prefs", "AnnVolume", p_settings->m_announcerVolume);
    p_settings->m_ambient = g_gameIni.GetInt("Prefs", "Ambient", p_settings->m_ambient);
    p_settings->m_textures = g_gameIni.GetInt("Prefs", "Textures", p_settings->m_textures);
    p_settings->m_particles = g_gameIni.GetInt("Prefs", "Particles", p_settings->m_particles);
    p_settings->m_forceFeedback = g_gameIni.GetInt("Prefs", "ForceFeedback", p_settings->m_forceFeedback);
    p_settings->m_gamePad = g_gameIni.GetInt("Prefs", "GamePad", p_settings->m_gamePad);
    p_settings->m_gamma = g_gameIni.GetInt("Prefs", "Gamma", p_settings->m_gamma);
    p_settings->m_resolution = g_gameIni.GetInt("Prefs", "ddmode", p_settings->m_resolution);
    p_settings->m_flipView = g_gameIni.GetInt("Prefs", "flipView", p_settings->m_flipView);
    p_settings->m_powerUps = g_gameIni.GetInt("Prefs", "powerUps", p_settings->m_powerUps);
    p_settings->m_physicsMode = g_gameIni.GetInt("Prefs", "physicsMode", p_settings->m_physicsMode);
    p_settings->m_raceType = g_gameIni.GetInt("Prefs", "raceType", p_settings->m_raceType);
    p_settings->m_raceLength = g_gameIni.GetInt("Prefs", "raceLength", p_settings->m_raceLength);
    p_settings->m_computerVehicle = g_gameIni.GetInt("Prefs", "computerVehicle", p_settings->m_computerVehicle);
    p_settings->m_computerOpponents = g_gameIni.GetInt("Prefs", "computerOpponents", p_settings->m_computerOpponents);
    p_settings->m_computerOpponentsM =
        g_gameIni.GetInt("Prefs", "computerOpponentsM", p_settings->m_computerOpponentsM);
    p_settings->m_showNames = g_gameIni.GetInt("Prefs", "showNames", p_settings->m_showNames);
    p_settings->m_showMap = g_gameIni.GetInt("Prefs", "showMap", p_settings->m_showMap);
    p_settings->m_showVehicleInfo = g_gameIni.GetInt("Prefs", "showVehicleInfo", p_settings->m_showVehicleInfo);
    p_settings->m_showPhysicsInfo = g_gameIni.GetInt("Prefs", "showPhysicsInfo", p_settings->m_showPhysicsInfo);
    p_settings->m_showControlInfo = g_gameIni.GetInt("Prefs", "showControlInfo", p_settings->m_showControlInfo);
    p_settings->m_showCollisionInfo = g_gameIni.GetInt("Prefs", "showCollisionInfo", p_settings->m_showCollisionInfo);
    p_settings->m_showBoundaryGrid = g_gameIni.GetInt("Prefs", "showBoundaryGrid", p_settings->m_showBoundaryGrid);
    p_settings->m_showHeightGrid = g_gameIni.GetInt("Prefs", "showHeightGrid", p_settings->m_showHeightGrid);
    p_settings->m_showTransponderGrid =
        g_gameIni.GetInt("Prefs", "showTransponderGrid", p_settings->m_showTransponderGrid);
    g_gameIni.GetString("Prefs", "WebSite", p_settings->m_webSite, sizeof(p_settings->m_webSite),
                        p_settings->m_webSite);

    for (int i = 0; g_tunedControls[i]; i++) {
        ControlInfo* info = (ControlInfo*) GetControlInfo(g_tunedControls[i]);

        if (info) {
            info->m_deadZone = g_gameIni.GetInt("Tuning", Format("%sDeadSpot", info->m_name), info->m_deadZone);
            info->m_saturation = g_gameIni.GetInt("Tuning", Format("%sRange", info->m_name), info->m_saturation);
        }
    }

    ((VehicleControls*) &g_vehicles)->Load();
    return 1;
}

// FUNCTION: RCRACERS 0x0042ebf0
bool __fastcall SaveSettings(Settings* p_settings)
{
    g_gameIni.WriteInt("Prefs", "Default", g_unk0x010daaac);
    g_gameIni.WriteInt("Prefs", "EngineVolume", p_settings->m_engineVolume);
    g_gameIni.WriteInt("Prefs", "SoundVolume", p_settings->m_soundVolume);
    g_gameIni.WriteInt("Prefs", "MusicVolume", p_settings->m_musicVolume);
    g_gameIni.WriteInt("Prefs", "AnnVolume", p_settings->m_announcerVolume);
    g_gameIni.WriteInt("Prefs", "Ambient", p_settings->m_ambient);
    g_gameIni.WriteInt("Prefs", "Textures", p_settings->m_textures);
    g_gameIni.WriteInt("Prefs", "Particles", p_settings->m_particles);
    g_gameIni.WriteInt("Prefs", "ForceFeedback", p_settings->m_forceFeedback);
    g_gameIni.WriteInt("Prefs", "GamePad", p_settings->m_gamePad);
    g_gameIni.WriteInt("Prefs", "Gamma", p_settings->m_gamma);
    g_gameIni.WriteInt("Prefs", "ddmode", p_settings->m_resolution);
    g_gameIni.WriteInt("Prefs", "flipView", p_settings->m_flipView);
    g_gameIni.WriteInt("Prefs", "powerUps", p_settings->m_powerUps);
    g_gameIni.WriteInt("Prefs", "physicsMode", p_settings->m_physicsMode);
    g_gameIni.WriteInt("Prefs", "raceType", p_settings->m_raceType);
    g_gameIni.WriteInt("Prefs", "raceLength", p_settings->m_raceLength);
    g_gameIni.WriteInt("Prefs", "computerVehicle", p_settings->m_computerVehicle);
    g_gameIni.WriteInt("Prefs", "computerOpponents", p_settings->m_computerOpponents);
    g_gameIni.WriteInt("Prefs", "computerOpponentsM", p_settings->m_computerOpponentsM);
    g_gameIni.WriteInt("Prefs", "showNames", p_settings->m_showNames);
    g_gameIni.WriteInt("Prefs", "showMap", p_settings->m_showMap);
    g_gameIni.WriteInt("Prefs", "showVehicleInfo", p_settings->m_showVehicleInfo);
    g_gameIni.WriteInt("Prefs", "showPhysicsInfo", p_settings->m_showPhysicsInfo);
    g_gameIni.WriteInt("Prefs", "showControlInfo", p_settings->m_showControlInfo);
    g_gameIni.WriteInt("Prefs", "showCollisionInfo", p_settings->m_showCollisionInfo);
    g_gameIni.WriteInt("Prefs", "showBoundaryGrid", p_settings->m_showBoundaryGrid);
    g_gameIni.WriteInt("Prefs", "showHeightGrid", p_settings->m_showHeightGrid);
    g_gameIni.WriteInt("Prefs", "showTransponderGrid", p_settings->m_showTransponderGrid);
    g_gameIni.WriteString("Prefs", "WebSite", p_settings->m_webSite);

    for (int i = 0; g_tunedControls[i]; i++) {
        const ControlInfo* info = GetControlInfo(g_tunedControls[i]);

        if (info) {
            g_gameIni.WriteInt("Tuning", Format("%sDeadSpot", info->m_name), info->m_deadZone);
            g_gameIni.WriteInt("Tuning", Format("%sRange", info->m_name), info->m_saturation);
        }
    }

    g_gameIni.Flush();
    ((VehicleControls*) &g_vehicles)->Save();
    return 1;
}

// FUNCTION: RCRACERS 0x0042ef50
void __fastcall SetDefaultSettings(Settings* p_settings)
{
    p_settings->m_musicVolume = 50;
    p_settings->m_gamma = 50;
    p_settings->m_engineVolume = 100;
    p_settings->m_soundVolume = 100;
    p_settings->m_announcerVolume = 100;
    p_settings->m_resolution = 0x2580320;
    p_settings->m_flipView = 1;
    p_settings->m_powerUps = 1;
    p_settings->m_physicsMode = 1;
    p_settings->m_raceType = 0;
    p_settings->m_raceLength = 5;
    p_settings->m_computerVehicle = 4;
    p_settings->m_computerOpponents = 3;
    p_settings->m_computerOpponentsM = 0;
    p_settings->m_textures = 1;
    p_settings->m_particles = 0;
    p_settings->m_forceFeedback = 0;
    p_settings->m_gamePad = 0;

    if (g_unk0x010dac2c && g_unk0x010dac28 >= 0x1f00000) {
        p_settings->m_ambient = 1;
    } else {
        p_settings->m_ambient = 0;
    }

    p_settings->m_showNames = 1;
    p_settings->m_showMap = 1;
    p_settings->m_showVehicleInfo = 0;
    p_settings->m_showPhysicsInfo = 0;
    p_settings->m_showControlInfo = 0;
    p_settings->m_showCollisionInfo = 0;
    p_settings->m_showBoundaryGrid = 0;
    p_settings->m_showHeightGrid = 0;
    p_settings->m_showTransponderGrid = 0;
    strncpy(p_settings->m_webSite, "http://www.sierra.de", sizeof(p_settings->m_webSite));

    for (int i = 0; g_tunedControls[i]; i++) {
        ControlInfo* info = (ControlInfo*) GetControlInfo(g_tunedControls[i]);

        if (info) {
            info->m_deadZone = 10;
            info->m_saturation = 100;
        }
    }

    for (int player = 0; player < 4; player++) {
        g_vehicles.SetDefaultControls(player);
    }
}
