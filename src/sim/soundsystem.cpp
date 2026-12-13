// Start and end of the sound and the music of the game

#include "chaos/io/inifile.h"
#include "menus/screens.h"
#include "shell/library.h"
#include "sim/musicplayer.h"
#include "sim/race.h"
#include "sim/sounddevice.h"
#include "sim/sounds.h"
#include "sim/track.h"

#define LIMIT(value, low, high) ((value) >= (high) ? (high) : (value) <= (low) ? (low) : (value))

extern int g_musicVolume;    // 0x10da940, percent, 0 = no music
extern int g_musicTrack;     // 0x471b08, 0 = none
extern IniFile g_gameIni;    // 0x10f4c80

// not rebuilt yet, names invented
int OpenDirectSound(unsigned int p_first, int p_count, const char* p_library, int p_isStreamed); // 0x40da10
void StopDeviceSound(int p_sound);                                                               // 0x440a60

bool IsMusicAtEnd();

// GLOBAL: RCRACERS 0x00471b60
MusicPlayer g_musicPlayer;

// FUNCTION: RCRACERS 0x0040c790
bool StartMusicSystem()
{
    g_musicPlayer.Open();
    UpdateMusicVolume();
    return true;
}

// FUNCTION: RCRACERS 0x0040c7b0
void StopMusicSystem()
{
    g_musicPlayer.Stop();
    g_musicPlayer.Close();
}

// FUNCTION: RCRACERS 0x0040c7d0
bool __fastcall ApplyMusicVolume(int p_unused)
{
    if (!g_musicVolume) {
        g_musicPlayer.Stop();
        UpdateMusicVolume();
        return false;
    }
    UpdateMusic();
    UpdateMusicVolume();
    return false;
}

// FUNCTION: RCRACERS 0x0040c800
bool IsMusicAtEnd()
{
    return g_musicPlayer.GetState() == 3;
}

// FUNCTION: RCRACERS 0x0040c820
void __fastcall UpdateMusicVolume()
{
    float volume = 1.0f - g_musicVolume * 0.01f;
    g_musicPlayer.SetVolume(LIMIT(volume, 0.0f, 1.0f));
}

// FUNCTION: RCRACERS 0x0040c8a0
void StopMusicTrack()
{
    g_musicPlayer.Stop();
    g_musicTrack = 0;
}

// FUNCTION: RCRACERS 0x0040c8c0
bool __fastcall PlayMusicTrack(int p_track)
{
    if (g_musicTrack == p_track && g_musicPlayer.GetState() == 2) {
        return true;
    }
    StopMusicTrack();
    g_musicTrack = p_track;
    if (!g_musicVolume) {
        return false;
    }
    return g_musicPlayer.Play(p_track);
}

// FUNCTION: RCRACERS 0x0040c910
bool StartTrackMusic(const char* p_name, int p_unused)
{
    if (PlayMusicTrack(g_gameIni.GetInt(p_name, "MusicID", 0) % 1000 + 1)) {
        return true;
    }
    return PlayMenuMusic();
}

// FUNCTION: RCRACERS 0x0040c940
bool PlayMenuMusic()
{
    return PlayMusicTrack(10);
}

// FUNCTION: RCRACERS 0x0040c950
bool PlayResultMusic()
{
    return PlayMusicTrack(11);
}

// FUNCTION: RCRACERS 0x0040c960
void UpdateMusic()
{
    if (g_musicVolume && g_musicTrack && IsMusicAtEnd()) {
        PlayMusicTrack(g_musicTrack);
    }
}

// FUNCTION: RCRACERS 0x0040c990
bool InitSound()
{
    OpenDirectSound(3000, 999, 0, 0);
    OpenWaveDevice(3000, 999);
    StartMusic(0);
    return true;
}

// FUNCTION: RCRACERS 0x0040c9c0
void ShutdownSound()
{
    ReleaseSoundDevices();
    ResetSoundState();
}

// FUNCTION: RCRACERS 0x0040c9d0
void StopAllSounds()
{
    for (int sound = 3000; sound < 4000; sound++) {
        StopDeviceSound(sound);
        UnloadDeviceSound(sound);
    }
    ResetSoundState();
}
