// the sound effects of the game and the queue of the announcer
#include <string.h>
#include <windows.h>
#include <mmsystem.h>

#include "chaos/sound/device.h"
#include "menus/settings.h"
#include "chaos/sound/dispatch.h"
#include "shell/library.h"
#include "sim/race.h"
#include "sim/sounds.h"
#include "sim/track.h"

extern Race g_race;

void StopAllSounds();                                     // 0x40c9d0
int PlayEffect(int p_sound, const SoundParams* p_params); // 0x40caa0
bool QueueAnnouncement(int p_sound, int p_pause);         // 0x40cdf0
void UpdateAnnouncements();                               // 0x40ce80

// a voice line that waits for its turn
struct Announcement {
    int m_sound;
    int m_pause; // milliseconds after its start before the next one
};

// GLOBAL: RCRACERS 0x004691f0
SoundParams g_singleSound = {0, 100, 0, 100};

// GLOBAL: RCRACERS 0x00471b10
Announcement g_announcements[4];

// the voice line that is running, 0 = none
// GLOBAL: RCRACERS 0x00471b30
int g_announcement;

// timeGetTime before which no further voice line starts
// GLOBAL: RCRACERS 0x00471b34
unsigned int g_announcementTime;

// GLOBAL: RCRACERS 0x00471b38
int g_announcementCount;

static inline int ClampVolume(int p_volume)
{
    if (p_volume >= 100) {
        return 100;
    }
    return p_volume > 0 ? p_volume : 0;
}

// despite the name it brings the effects to the volume of the settings, always full in a race
// FUNCTION: RCRACERS 0x0040ca00
bool StartMusic(int p_unused)
{
    if (g_race.IsRunning()) {
        SetDeviceEnabled(3000, 1);
        SetDeviceVolume(3000, 100);
        return false;
    }

    if (!g_prefs.m_soundVolume) {
        StopAllSounds();
    }
    SetDeviceEnabled(3000, g_prefs.m_soundVolume != 0);
    SetDeviceVolume(3000, g_prefs.m_soundVolume);
    return false;
}

// FUNCTION: RCRACERS 0x0040ca70
bool IsSoundIdle(int p_sound)
{
    if (p_sound) {
        return IsDeviceSoundPlaying(p_sound) == 0;
    }
    return true;
}

// FUNCTION: RCRACERS 0x0040ca90
void StopSound(int p_sound)
{
    StopDeviceSound(p_sound);
    UnloadDeviceSound(p_sound);
}

// FUNCTION: RCRACERS 0x0040caa0
int PlayEffect(int p_sound, const SoundParams* p_params)
{
    if (!p_sound) {
        return 0;
    }

    int flags = 5;
    int volume = 100;

    if (g_race.IsRunning()) {
        if (p_sound >= 3200 && p_sound <= 3328) {
            volume = g_prefs.m_announcerVolume;
        } else if (p_sound >= 3033 && p_sound <= 3038) {
            volume = g_prefs.m_engineVolume;
        } else {
            volume = g_prefs.m_soundVolume;
        }
    } else {
        if (!g_prefs.m_soundVolume) {
            return 0;
        }
        if (p_sound >= 3200 && p_sound <= 3328) {
            volume = g_prefs.m_announcerVolume * 100 / g_prefs.m_soundVolume;
        }
    }

    if (p_params) {
        volume = ClampVolume(p_params->m_volume * volume / 100);
        if (p_params->m_loop) {
            flags = 7;
        }
    }

    if (p_sound >= 3051 && p_sound <= 3058) {
        volume = g_prefs.m_musicVolume;
    }

    return PlayDeviceSound(p_sound, 0, flags, 0, volume, 0);
}

// starts the sound or only adjusts the volume of a running one
// FUNCTION: RCRACERS 0x0040cba0
bool UpdateSound(int p_sound, const SoundParams* p_params)
{
    if (IsSoundIdle(p_sound)) {
        return StartSound(p_sound, p_params) != 0;
    }

    int volume = 100;

    if (g_race.IsRunning()) {
        if (p_sound >= 3200 && p_sound <= 3328) {
            volume = g_prefs.m_announcerVolume;
        } else if (p_sound >= 3033 && p_sound <= 3038) {
            volume = g_prefs.m_engineVolume;
        } else {
            volume = g_prefs.m_soundVolume;
        }
    } else {
        if (p_sound >= 3200 && p_sound <= 3328) {
            volume = g_prefs.m_announcerVolume * 100 / g_prefs.m_soundVolume;
        }
    }

    SetDeviceVolume(p_sound, ClampVolume(p_params->m_volume * volume / 100));
    return true;
}

// FUNCTION: RCRACERS 0x0040cc80
int StartSound(int p_sound, const void* p_params)
{
    if (p_sound >= 3200 && p_sound <= 3328) {
        QueueAnnouncement(p_sound, 0);
        return 0;
    }
    return PlayEffect(p_sound, (const SoundParams*) p_params);
}

// FUNCTION: RCRACERS 0x0040cca0
int StartSoundAt(int p_sound, const Vector3& p_position, const void* p_params)
{
    int loudness = GetLoudness(p_position);

    if (loudness <= 0) {
        return 0;
    }
    if (loudness < 100) {
        SoundParams params;

        if (p_params) {
            const SoundParams* source = (const SoundParams*) p_params;

            params = *source;
            params.m_volume = source->m_volume * loudness / 100;
        } else {
            params = g_singleSound;
            params.m_volume = loudness;
        }
        return StartSound(p_sound, &params);
    }
    return StartSound(p_sound, p_params);
}

// FUNCTION: RCRACERS 0x0040cd70
void UpdateSound()
{
    TBSoundDevice* device = FindSoundDevice(3000);

    if (device) {
        device->Update();
    }
    UpdateAnnouncements();
}

// FUNCTION: RCRACERS 0x0040cd90
void ClearAnnouncements()
{
    g_announcement = 0;
    g_announcementCount = 0;
    memset(g_announcements, 0, sizeof(g_announcements));
    g_announcementTime = 0;
}

// true while the announcer has nothing left to say
// FUNCTION: RCRACERS 0x0040cdc0
bool IsSoundStarted()
{
    if (g_announcement && !IsSoundIdle(g_announcement)) {
        return false;
    }
    return g_announcementCount == 0;
}

// FUNCTION: RCRACERS 0x0040cdf0
bool QueueAnnouncement(int p_sound, int p_pause)
{
    for (int i = 0; i < g_announcementCount; i++) {
        if (g_announcements[i].m_sound == p_sound) {
            return false;
        }
    }
    if (p_sound && !IsSoundIdle(p_sound)) {
        return false;
    }

    // the oldest one makes room
    if (g_announcementCount >= 4) {
        for (int j = 0; j < g_announcementCount - 1; j++) {
            g_announcements[j] = g_announcements[j + 1];
        }
        g_announcementCount--;
    }
    if (g_announcementCount < 4) {
        g_announcements[g_announcementCount].m_sound = p_sound;
        g_announcements[g_announcementCount].m_pause = p_pause;
        g_announcementCount++;
        UpdateSound();
        return true;
    }
    return false;
}

// FUNCTION: RCRACERS 0x0040ce80
void UpdateAnnouncements()
{
    if (!g_announcementCount) {
        return;
    }

    bool idle = true;

    if (g_announcement && !IsSoundIdle(g_announcement)) {
        idle = false;
    }

    if (timeGetTime() >= g_announcementTime && idle) {
        g_announcement = g_announcements[0].m_sound;
        g_announcementTime = g_announcements[0].m_pause;

        int count = g_announcementCount - 1;
        for (int i = 0; i < count; i++) {
            g_announcements[i] = g_announcements[i + 1];
        }
        g_announcementCount = count;
        g_announcementTime += timeGetTime();

        SoundParams params = g_singleSound;

        PlayEffect(g_announcement, &params);
    }
}
