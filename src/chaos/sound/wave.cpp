// The sound device that plays one wave file at a time through winmm, without DirectSound.
// NO-EH (the original has no unwind tables here)
#include <stdio.h>
#include <windows.h>
#include <mmsystem.h>

#include "chaos/misc/error.h"
#include "chaos/misc/memory.h"
#include "chaos/sound/device.h"
#include "shell/windowlib.h"
#include "sim/sounddevice.h"
#include "sim/track.h"
#include "util/string.h"

#define WAVE_SOUND_COUNT 500
#define WAVE_CHANNEL_COUNT 1
#define WAVE_MAX_LENGTH 30000 // ms

// plays through sndPlaySound, name from the RTTI of the original, SIZE 0x10
// VTABLE: RCRACERS 0x00463798
class TBSoundDeviceWave : public TBSoundDevice {
public:
    virtual void Release();
    virtual int Play(unsigned int p_id, unsigned int p_priority, unsigned int p_flags, int p_pan, int p_volume,
                     int p_frequency);
    virtual void Stop(unsigned int p_id);
    virtual void Update();
    virtual int Load(unsigned int p_id);
    virtual int Unload(unsigned int p_id);
    virtual int IsPlaying(unsigned int p_id);
    virtual int SetEnabled(int p_enabled);
    virtual int Pause(int p_pause);
    virtual char* GetFileName(unsigned int p_id);

    // p_mode 1 loads it and counts a user, -1 gives it back
    int FindSound(unsigned int p_id, int p_mode);
    void CheckChannels(); // frees the ones that are done
};

struct WaveSound {
    WaveData* m_wave;      // 0x00
    unsigned int m_id;     // 0x04, 0 = free
    unsigned char m_users; // 0x08
};

struct WaveChannel {
    WaveData* m_wave;   // 0x00, 0 = silent
    short m_sound;      // 0x04, index into g_waveSounds, -1 = free
    unsigned int m_end; // 0x08, in timeGetTime
    int m_priority;     // 0x0c, never set
    int m_isLooped;     // 0x10
};

// a list of streams that nothing in the game fills, name invented
class TBSoundStream {
public:
    virtual void Unk0x00();
    virtual void Unk0x04();
    virtual void Stop();

    char m_unk0x04[0x28];  // 0x04
    TBSoundStream* m_next; // 0x2c
};

// GLOBAL: RCRACERS 0x0046cf1c
int g_waveIsEnabled = 1;

// GLOBAL: RCRACERS 0x010dd52c
static TBSoundStream* g_soundStreams;

// GLOBAL: RCRACERS 0x010dd530
static int g_waveDevices;

// GLOBAL: RCRACERS 0x010dd534
static char g_waveFileName[300];

// GLOBAL: RCRACERS 0x010dd660
static int g_waveIsPaused;

// GLOBAL: RCRACERS 0x010dd668
static WaveSound g_waveSounds[WAVE_SOUND_COUNT] = {0};

// GLOBAL: RCRACERS 0x010dedd8
static WaveChannel g_waveChannels[WAVE_CHANNEL_COUNT] = {0};

// GLOBAL: RCRACERS 0x010dedec
static char g_waveExtension[12];

static inline void FreeWaveSound(WaveSound* p_sound)
{
    FreeMemory(p_sound->m_wave);
    p_sound->m_wave = 0;
    p_sound->m_users = 0;
    p_sound->m_id = 0;
}

// the functions of TBSoundDevice that do nothing, folded with each other in the original

// SYNTHETIC: RCRACERS 0x00440e30
// TBSoundDevice::Play

// SYNTHETIC: RCRACERS 0x00440e40
// TBSoundDevice::SetVolume

// the one that returns 0 is also the track's, reccmp takes one name per address and script.cpp calls this one
// FUNCTION: RCRACERS 0x00440e50
int Track::GetValue(int p_id)
{
    return 0;
}

// FUNCTION: RCRACERS 0x00440e60
void StopSoundStreams()
{
    for (TBSoundStream* stream = g_soundStreams; stream; stream = stream->m_next) {
        stream->Stop();
    }
}

// FUNCTION: RCRACERS 0x00440e80
int OpenWaveDevice(unsigned int p_first, int p_count)
{
    if (FindSoundDevice(p_first) || FindSoundDevice(p_first + p_count)) {
        g_lastError = 0xd;
        return 0;
    }
    if (!g_waveDevices) {
        g_waveChannels[0].m_sound = -1;
        CopyString(g_waveExtension, ".wav");
    }
    g_waveDevices++;

    TBSoundDeviceWave* device = new TBSoundDeviceWave;

    if (!device) {
        g_lastError = 8;
        return 0;
    }
    device->m_first = p_first;
    device->m_count = p_count;
    return 1;
}

// FUNCTION: RCRACERS 0x00440f20
void TBSoundDeviceWave::Release()
{
    if (--g_waveDevices == 0) {
        sndPlaySoundA(0, 0);
        sndPlaySoundA(0, 0);
        g_waveChannels[0].m_sound = -1;
        for (int i = 0; i < WAVE_SOUND_COUNT; i++) {
            FreeWaveSound(&g_waveSounds[i]);
        }
    }
    delete this;
}

// FUNCTION: RCRACERS 0x00440f90
int TBSoundDeviceWave::Play(unsigned int p_id, unsigned int p_priority, unsigned int p_flags, int p_pan, int p_volume,
                            int p_frequency)
{
    CheckChannels();
    if (p_id != m_first && !g_waveIsPaused && g_waveIsEnabled && GetFileName(p_id)) {
        WaveChannel* channel = 0;
        WaveChannel* quietest = 0;
        unsigned int lowest = p_priority;
        for (int i = 0; i < WAVE_CHANNEL_COUNT; i++) {
            if (!g_waveChannels[i].m_wave) {
                channel = &g_waveChannels[i];
                break;
            }
            if (g_waveChannels[i].m_priority <= (int) lowest) {
                lowest = g_waveChannels[i].m_priority;
                quietest = &g_waveChannels[i];
            }
        }
        if (!channel) {
            if (!quietest || (lowest >= p_priority && (p_flags & 1))) {
                return 0;
            }
            channel = quietest;
        }
        if (channel->m_wave) {
            Stop(g_waveSounds[channel->m_sound].m_id);
        }

        int sound = FindSound(p_id, 1);

        if (sound != -1) {
            channel->m_wave = g_waveSounds[sound].m_wave;
            channel->m_end = timeGetTime() + channel->m_wave->m_size * 1000 / channel->m_wave->m_bytesPerSecond;
            channel->m_sound = sound;
            channel->m_isLooped = (p_flags >> 1) & 1;
            return sndPlaySoundA((const char*) g_waveSounds[sound].m_wave, (channel->m_isLooped ? SND_LOOP : 0) | SND_ASYNC | SND_NODEFAULT | SND_MEMORY);
        }
    }
    return 0;
}

// FUNCTION: RCRACERS 0x004410c0
void TBSoundDeviceWave::Stop(unsigned int p_id)
{
    if (p_id == m_first) {
        if (g_waveChannels[0].m_wave) {
            Stop(g_waveSounds[g_waveChannels[0].m_sound].m_id);
        }
    } else {
        unsigned int now = timeGetTime();
        int sound = FindSound(p_id, 0);

        if (sound != -1) {
            WaveChannel* channel = g_waveChannels;

            for (int i = 0; i < WAVE_CHANNEL_COUNT; channel++, i++) {
                if (sound == channel->m_sound) {
                    PlaySoundA(0, 0, 0);
                    channel->m_end = now;
                    channel->m_isLooped = 0;
                    CheckChannels();
                    return;
                }
            }
        }
    }
}

// FUNCTION: RCRACERS 0x00441150
int TBSoundDeviceWave::IsPlaying(unsigned int p_id)
{
    int sound = FindSound(p_id, 0);

    if (sound != -1) {
        WaveChannel* channel = g_waveChannels;

        for (int i = 0; i < WAVE_CHANNEL_COUNT; channel++, i++) {
            if (channel->m_sound == sound) {
                return (timeGetTime() < channel->m_end) | channel->m_isLooped;
            }
        }
    }
    return 0;
}

// FUNCTION: RCRACERS 0x004411a0
int TBSoundDeviceWave::Load(unsigned int p_id)
{
    return FindSound(p_id, 1) >= 0;
}

// FUNCTION: RCRACERS 0x004411c0
int TBSoundDeviceWave::Unload(unsigned int p_id)
{
    int sound;

    if (p_id != m_first) {
        sound = FindSound(p_id, 0);
        if (sound < 0) {
            return 0;
        }
        int users = g_waveSounds[sound].m_users;
        WaveChannel* channel = g_waveChannels;

        for (int i = 0; i < WAVE_CHANNEL_COUNT; i++, channel++) {
            if (channel->m_sound == sound) {
                users--;
            }
        }
        if (users > 0) {
            g_waveSounds[sound].m_users--;
            if (--users > 0) {
                return 0;
            }
        }
    }
    WaveChannel* channel = g_waveChannels;

    for (int i = 0; i < WAVE_CHANNEL_COUNT; i++, channel++) {
        int other = channel->m_sound;
        if ((short) other >= 0 && (g_waveSounds[(short) other].m_id == p_id || p_id == m_first)) {
            sndPlaySoundA(0, 0);
            channel->m_wave = 0;
            channel->m_sound = -1;
        }
    }
    if (p_id == m_first) {
        for (int j = 0; j < WAVE_SOUND_COUNT; j++) {
            FreeWaveSound(&g_waveSounds[j]);
        }
        return 1;
    }
    FreeMemory(g_waveSounds[sound].m_wave);
    g_waveSounds[sound].m_wave = 0;
    g_waveSounds[sound].m_users = 0;
    g_waveSounds[sound].m_id = 0;
    return 1;
}

// FUNCTION: RCRACERS 0x004412c0
int TBSoundDeviceWave::Pause(int p_pause)
{
    if (g_waveIsPaused != p_pause && p_pause != -1) {
        g_waveIsPaused = p_pause;
        if (p_pause) {
            Stop(m_first);
        }
    }
    return g_waveIsPaused;
}

// FUNCTION: RCRACERS 0x004412f0
void TBSoundDeviceWave::Update()
{
    CheckChannels();
}

// FUNCTION: RCRACERS 0x00441300
int TBSoundDeviceWave::SetEnabled(int p_enabled)
{
    int previous = g_waveIsEnabled;

    if (!p_enabled) {
        Stop(m_first);
    }
    if (p_enabled >= 0) {
        g_waveIsEnabled = p_enabled;
    }
    return previous;
}

// FUNCTION: RCRACERS 0x00441340
char* TBSoundDeviceWave::GetFileName(unsigned int p_id)
{
    if (p_id == m_first) {
        CopyString(g_waveFileName, "WAVE audio device");
        return g_waveFileName;
    }
    sprintf(g_waveFileName, "sx_%04d%s", p_id, g_waveExtension);
    return g_waveFileName;
}

// FUNCTION: RCRACERS 0x00441390
int TBSoundDeviceWave::FindSound(unsigned int p_id, int p_mode)
{
    int unused = -1;

    for (int i = 0; i < WAVE_SOUND_COUNT; i++) {
        if (g_waveSounds[i].m_id == p_id) {
            if (p_mode > 0) {
                g_waveSounds[i].m_users++;
            } else if (p_mode < 0) {
                if (g_waveSounds[i].m_users) {
                    g_waveSounds[i].m_users--;
                }
                if (!g_waveSounds[i].m_users) {
                    Unload(p_id);
                    return -1;
                }
            }
            return i;
        }
        if (unused < 0 && !g_waveSounds[i].m_id) {
            unused = i;
        }
    }
    if (unused >= 0 && p_mode > 0) {
        char* name = GetFileName(p_id);

        if (name) {
            g_waveSounds[unused].m_wave = ReadWave(name, 0);
            if (g_waveSounds[unused].m_wave) {
                g_waveSounds[unused].m_id = p_id;
                g_waveSounds[unused].m_users = 1;
                return unused;
            }
        }
    }
    return -1;
}

// FUNCTION: RCRACERS 0x00441450
void TBSoundDeviceWave::CheckChannels()
{
    unsigned int now = timeGetTime();
    WaveChannel* channel = g_waveChannels;

    for (int i = 0; i < WAVE_CHANNEL_COUNT; i++, channel++) {
        if (channel->m_sound >= 0) {
            if (!channel->m_wave
                || (now >= channel->m_end || channel->m_end - now >= WAVE_MAX_LENGTH) && !channel->m_isLooped) {
                FindSound(g_waveSounds[channel->m_sound].m_id, -1);
                channel->m_sound = -1;
                channel->m_wave = 0;
            }
        }
    }
    OnStreamed(0);
}
