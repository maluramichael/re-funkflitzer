#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

#include "chaos/io/resource.h"
#include "chaos/misc/memory.h"
#include "chaos/sound/device.h"
#include "sim/track.h"
#include "util/string.h"

#define SOUND_COUNT 500
#define CHANNEL_COUNT 16
#define STREAM_SIZE 0x15800
#define UNPACK_SIZE 0xac00
#define TIMER_PERIOD 50
#define HANDLE_FLAG 0x8000000
#define TAG_PACKED 0x31574254 // "TBW1"

// plays through DirectSound, name from the RTTI of the original, SIZE 0x20
// VTABLE: RCRACERS 0x00462ccc
class TBSoundDeviceDirect : public TBSoundDevice {
public:
    TBSoundDeviceDirect();
    ~TBSoundDeviceDirect();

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
    virtual int SetVolume(unsigned int p_id, int p_volume);
    virtual int SetPan(unsigned int p_id, int p_pan);
    virtual int SetFrequency(unsigned int p_id, int p_frequency);
    virtual char* GetFileName(unsigned int p_id);
    // fills the buffer of a streamed channel
    virtual int Stream(int p_channel, int p_mode);

    // p_mode 1 loads it and counts a user, -1 gives it back
    int FindSound(unsigned int p_id, int p_mode);
    void CheckChannels(); // frees the ones that are done
    int CreateBuffer(const char* p_name, IDirectSoundBuffer** p_buffer, int* p_size);

    // in DirectSound's hundredths of a decibel, p_volume in percent, < 0 = the device's
    int GetAttenuation(int p_volume) const;

    int m_isPaused;   // 0x10
    int m_isEnabled;  // 0x14
    int m_volume;     // 0x18, percent
    int m_isStreamed; // 0x1c
};

// VTABLE: RCRACERS 0x00462d10
class TBSoundDeviceDirectStream : public TBSoundDeviceDirect {
public:
    virtual int Play(unsigned int p_id, unsigned int p_priority, unsigned int p_flags, int p_pan, int p_volume,
                     int p_frequency);
};

// gives back everything when the program ends
class SoundShutdown {
public:
    SoundShutdown() {}
    ~SoundShutdown();
};

struct LoadedSound {
    IDirectSoundBuffer* m_buffer; // 0x00
    unsigned int m_id;            // 0x04, 0 = free
    unsigned char m_users;        // 0x08
    int m_size;                   // 0x0c
};

struct SoundChannel {
    IDirectSoundBuffer* m_buffer;  // 0x00
    FILE* m_file;                  // 0x04, of a streamed sound
    int m_bytesLeft;               // 0x08
    int m_writePosition;           // 0x0c
    int m_playPosition;            // 0x10, -1 = not started
    int m_bytesPerSecond;          // 0x14
    int m_loopStart;               // 0x18, in the file, 0 = no loop
    AdpcmState m_state;            // 0x1c
    int m_isPacked;                // 0x44
    short m_sound;                 // 0x48, index into g_loadedSounds, -1 = free
    unsigned char m_streaming;     // 0x4a
    volatile unsigned char m_lock; // 0x4b
    int m_priority;                // 0x4c
};

extern HWND g_window;   // 0x10dbefc
extern int g_lastError; // 0x10dd0b4

void CALLBACK SoundTimer(UINT p_timer, UINT p_message, DWORD p_user, DWORD p_first, DWORD p_second);
void SetSoundFormat(int p_channels, int p_rate, int p_bits);
int ReadStream(AdpcmState* p_state, void* p_target, int p_size, FILE* p_file, int p_isPacked);

// GLOBAL: RCRACERS 0x00469230
int g_usePan = 1;

// percent of the volume, loud first, to decibel
// GLOBAL: RCRACERS 0x00469234
signed char g_attenuation[101] = {
    0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4,
    4, 5, 5, 5, 6, 6, 7, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 13, 13,
    14, 14, 15, 15, 16, 17, 17, 18, 19, 19, 20, 21, 21, 22, 23, 24, 24, 25, 26, 27,
    27, 28, 29, 30, 31, 31, 32, 33, 34, 35, 36, 36, 37, 38, 39, 40, 41, 42, 43, 44,
    45, 46, 47, 48, 49, 50, 51, 56, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64,
    65};

// GLOBAL: RCRACERS 0x00471b98
int g_formatBits;

// GLOBAL: RCRACERS 0x00471b9c
int g_soundDevices;

// GLOBAL: RCRACERS 0x00471ba0
static SoundShutdown g_soundShutdown;

// SYNTHETIC: RCRACERS 0x0040d910
// $E4

// SYNTHETIC: RCRACERS 0x0040d920
// $E1

// SYNTHETIC: RCRACERS 0x0040d930
// $E3

// SYNTHETIC: RCRACERS 0x0040d940
// $E2

// GLOBAL: RCRACERS 0x00471ba4
HMODULE g_directSoundModule;

// GLOBAL: RCRACERS 0x00471ba8
LoadedSound g_loadedSounds[SOUND_COUNT];

// GLOBAL: RCRACERS 0x00473ae8
int g_pauseCount;

// GLOBAL: RCRACERS 0x00473aec
int g_formatRate;

// GLOBAL: RCRACERS 0x00473af0
MMRESULT g_soundTimer;

// GLOBAL: RCRACERS 0x00473af4
int g_isInSoundTimer;

// GLOBAL: RCRACERS 0x00473af8
SoundChannel g_channels[CHANNEL_COUNT];

// GLOBAL: RCRACERS 0x00473ff8
int g_formatChannels;

// GLOBAL: RCRACERS 0x00474000
CRITICAL_SECTION g_soundLock;

// GLOBAL: RCRACERS 0x00474018
IDirectSound* g_directSound;

// GLOBAL: RCRACERS 0x0047401c
char g_soundExtension[12];

// GLOBAL: RCRACERS 0x00474028
char g_soundFileName[300];

// GLOBAL: RCRACERS 0x00474154
DWORD g_soundTimerStart;

// GLOBAL: RCRACERS 0x00474158
int g_lockCollisions;

// GLOBAL: RCRACERS 0x0047415c
int g_soundMemory;

// GLOBAL: RCRACERS 0x00474160
int g_reloadSounds;

// GLOBAL: RCRACERS 0x00474164
int g_useFrequency;

// GLOBAL: RCRACERS 0x00474168
void* g_unpackBuffer;

static inline void LockChannel(SoundChannel* p_channel)
{
    ++p_channel->m_lock;
    while (p_channel->m_lock == 2) {
        g_lockCollisions++;
    }
    if (!p_channel->m_lock) {
        ++p_channel->m_lock;
    }
}

static inline void FreeSound(LoadedSound* p_sound)
{
    if (p_sound->m_buffer) {
        p_sound->m_buffer->Release();
    }
    p_sound->m_buffer = 0;
    p_sound->m_users = 0;
    p_sound->m_id = 0;
    g_soundMemory -= p_sound->m_size;
    p_sound->m_size = 0;
}

// the same by index, as Unload addresses a single sound
static inline void FreeSoundAt(int p_sound)
{
    if (g_loadedSounds[p_sound].m_buffer) {
        g_loadedSounds[p_sound].m_buffer->Release();
    }
    g_soundMemory -= g_loadedSounds[p_sound].m_size;
    g_loadedSounds[p_sound].m_buffer = 0;
    g_loadedSounds[p_sound].m_users = 0;
    g_loadedSounds[p_sound].m_id = 0;
    g_loadedSounds[p_sound].m_size = 0;
}

static inline void StartSoundTimer()
{
    if (timeBeginPeriod(TIMER_PERIOD) == 0) {
        g_soundTimer = timeSetEvent(TIMER_PERIOD, 10, SoundTimer, 0, TIME_PERIODIC);
        if (!g_soundTimer) {
            timeEndPeriod(TIMER_PERIOD);
        } else {
            g_soundTimerStart = timeGetTime();
        }
    }
}

static inline void StopSoundTimer()
{
    if (g_soundTimer) {
        timeKillEvent(g_soundTimer);
        timeEndPeriod(TIMER_PERIOD);
        g_soundTimer = 0;
    }
}

typedef HRESULT(WINAPI* DirectSoundCreateProc)(GUID*, IDirectSound**, IUnknown*);

static inline int CreateDirectSound()
{
    DirectSoundCreateProc create =
        (DirectSoundCreateProc) GetProcAddress(g_directSoundModule, "DirectSoundCreate");

    if (!g_directSoundModule || !create || create(0, &g_directSound, 0)) {
        return 0;
    }
    if (g_directSound->SetCooperativeLevel(g_window, DSSCL_PRIORITY)
        && g_directSound->SetCooperativeLevel(g_window, DSSCL_NORMAL)) {
        return 0;
    }
    return 1;
}

static inline int GetPanValue(int p_pan)
{
    if (p_pan <= -127) {
        return -10000;
    }
    if (p_pan >= 127) {
        return 10000;
    }
    return p_pan * 2000 / 127;
}

static inline int ClampFrequency(int p_frequency)
{
    if (p_frequency == 0) {
        return 0;
    }
    if (p_frequency <= 100) {
        return 100;
    }
    if (p_frequency >= 100000) {
        return 100000;
    }
    return p_frequency;
}

inline int TBSoundDeviceDirect::GetAttenuation(int p_volume) const
{
    signed char decibel;

    if (p_volume < 0) {
        decibel = g_attenuation[100 - m_volume];
    } else {
        int percent = p_volume * m_volume / 100;

        decibel = percent >= 100 ? g_attenuation[0] : g_attenuation[100 - percent];
    }
    return decibel * -100;
}

// FUNCTION: RCRACERS 0x0040d950
SoundShutdown::~SoundShutdown()
{
    if (g_soundDevices > 0 && g_directSound) {
        TBSoundDeviceDirect* device = new TBSoundDeviceDirect;

        g_soundDevices = 1;
        device->Release();
    }
}

// FUNCTION: RCRACERS 0x0040d9d0
TBSoundDeviceDirect::TBSoundDeviceDirect()
{
    m_isEnabled = 1;
    m_volume = 100;
    m_isPaused = 0;
}

// FUNCTION: RCRACERS 0x0040da00
TBSoundDeviceDirect::~TBSoundDeviceDirect()
{
}

// FUNCTION: RCRACERS 0x0040da10
int OpenDirectSound(unsigned int p_first, int p_count, const char* p_library, int p_isStreamed)
{
    if (FindSoundDevice(p_first) || FindSoundDevice(p_first + p_count)) {
        g_lastError = 0xd;
        return 0;
    }

    if (!g_soundDevices) {
        g_directSoundModule = LoadLibraryA(p_library ? p_library : "DSOUND.DLL");
        if (!g_directSoundModule || !CreateDirectSound()) {
            if (g_directSound) {
                g_directSound->Release();
            }
            g_directSound = 0;
            g_lastError = 0xe;
            return 0;
        }
        InitializeCriticalSection(&g_soundLock);
        for (int i = 0; i < CHANNEL_COUNT; i++) {
            g_channels[i].m_sound = -1;
        }
        StartSoundTimer();
        if (!g_unpackBuffer) {
            g_unpackBuffer = AllocMemory(UNPACK_SIZE, 0);
        }
        CopyString(g_soundExtension, ".wav");
    }
    g_soundDevices++;

    TBSoundDeviceDirect* device;

    if (p_isStreamed) {
        device = new TBSoundDeviceDirectStream;
    } else {
        device = new TBSoundDeviceDirect;
    }
    if (!device) {
        g_lastError = 8;
        return 0;
    }
    device->m_isStreamed = p_isStreamed;
    device->m_count = p_count;
    device->m_first = p_first;
    return 1;
}

// FUNCTION: RCRACERS 0x0040dc60
void SetSoundFormat(int p_channels, int p_rate, int p_bits)
{
    if (!p_channels) {
        p_channels = g_formatChannels;
    }
    if (!p_rate) {
        p_rate = g_formatRate;
    }
    if (!p_bits) {
        p_bits = g_formatBits;
    }
    if ((p_channels || p_rate || p_bits) && g_directSound) {
        DSBUFFERDESC description;
        IDirectSoundBuffer* buffer;

        memset(&description, 0, sizeof(description));
        description.dwSize = sizeof(description);
        description.dwFlags = DSBCAPS_PRIMARYBUFFER;
        if (g_directSound->CreateSoundBuffer(&description, &buffer, 0) == 0) {
            WAVEFORMATEX format;

            memset(&format, 0, sizeof(format));
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = p_channels;
            format.nSamplesPerSec = p_rate;
            format.wBitsPerSample = p_bits;
            format.nAvgBytesPerSec = p_bits / 8 * p_channels * p_rate;
            format.nBlockAlign = p_channels * p_bits / 8;
            if (buffer->SetFormat(&format) == 0) {
                g_formatChannels = format.nChannels;
                g_formatRate = format.nSamplesPerSec;
                g_formatBits = format.wBitsPerSample;
            }
            buffer->SetVolume(0);
            buffer->SetPan(0);
            buffer->SetFrequency(0);
            buffer->Play(0, 0, DSBPLAY_LOOPING);
            buffer->Release();
        }
    }
}

// FUNCTION: RCRACERS 0x0040ddc0
void TBSoundDeviceDirect::Release()
{
    if (--g_soundDevices == 0 && g_directSound) {
        StopSoundTimer();
        SoundChannel* channel = g_channels;

        for (int i = 0; i < CHANNEL_COUNT; i++, channel++) {

            LockChannel(channel);
            if (channel->m_buffer) {
                channel->m_buffer->Stop();
                channel->m_buffer->Release();
            }
            if (channel->m_file) {
                fclose(channel->m_file);
            }
            channel->m_sound = -1;
            channel->m_buffer = 0;
            channel->m_file = 0;
            channel->m_streaming = 0;
            channel->m_lock = 0;
        }
        for (int j = 0; j < SOUND_COUNT; j++) {
            FreeSound(&g_loadedSounds[j]);
        }
        if (g_directSound) {
            g_directSound->Release();
            g_directSound = 0;
        }
        if (g_directSoundModule) {
            FreeLibrary(g_directSoundModule);
            g_directSoundModule = 0;
        }
        if (g_unpackBuffer) {
            FreeMemory(g_unpackBuffer);
        }
        g_unpackBuffer = 0;
        DeleteCriticalSection(&g_soundLock);
        delete this;
        return;
    }
    delete this;
}

// FUNCTION: RCRACERS 0x0040df40
int TBSoundDeviceDirect::Play(unsigned int p_id, unsigned int p_priority, unsigned int p_flags, int p_pan, int p_volume,
                              int p_frequency)
{
    CheckChannels();
    p_id &= ~HANDLE_FLAG;
    if (p_id == m_first || m_isPaused || !m_isEnabled) {
        return 0;
    }
    if (!g_directSound) {
        Pause(0);
        if (!g_directSound) {
            return 0;
        }
    }
    if (GetAttenuation(p_volume) < -6000) {
        return 0;
    }
    if (p_flags & 4) {
        for (int i = 0; i < CHANNEL_COUNT; i++) {
            if (g_channels[i].m_sound >= 0 && g_loadedSounds[g_channels[i].m_sound].m_id == p_id) {
                return 0;
            }
        }
    }

    SoundChannel* channel = 0;
    SoundChannel* weakest = 0;
    int index;
    int weakestIndex;
    int lowest = p_priority;

    for (int i = 0; i < CHANNEL_COUNT; i++) {
        if (g_channels[i].m_sound < 0) {
            channel = &g_channels[i];
            index = i;
            break;
        }
        if (g_channels[i].m_priority <= lowest) {
            weakest = &g_channels[i];
            lowest = weakest->m_priority;
            weakestIndex = i;
        }
    }
    if (!channel) {
        if (!weakest) {
            return 0;
        }
        if (lowest >= p_priority && (p_flags & 1)) {
            return 0;
        }
        channel = weakest;
        index = weakestIndex;
    }
    if (channel->m_buffer) {
        Stop(index | HANDLE_FLAG);
    }

    EnterCriticalSection(&g_soundLock);
    channel->m_lock = 1;

    DWORD status;
    int sound = FindSound(p_id, (~p_flags >> 3) & 1);

    if (sound >= 0) {
        if (p_flags & 8) {
            g_loadedSounds[sound].m_users++;
        }
        if (g_directSound->DuplicateSoundBuffer(g_loadedSounds[sound].m_buffer, &channel->m_buffer) == 0
            && channel->m_buffer) {
            channel->m_buffer->SetVolume(GetAttenuation(p_volume));
            channel->m_buffer->SetPan(GetPanValue(p_pan));
            channel->m_buffer->SetFrequency(ClampFrequency(p_frequency));
            channel->m_buffer->GetStatus(&status);
            if ((status == DSBSTATUS_BUFFERLOST && !Stream(index, 1))
                || channel->m_buffer->Play(0, 0, (p_flags >> 1) & 1)) {
                channel->m_buffer->Release();
                channel->m_buffer = 0;
                FindSound(p_id, -1);
                channel->m_sound = -1;
            } else {
                channel->m_isPacked = 0;
                channel->m_streaming = 0;
                channel->m_sound = sound;
                channel->m_lock = 0;
                channel->m_priority = p_priority;
                LeaveCriticalSection(&g_soundLock);
                return index | HANDLE_FLAG;
            }
        }
    }
    channel->m_lock = 0;
    LeaveCriticalSection(&g_soundLock);
    return 0;
}

// FUNCTION: RCRACERS 0x0040e2a0
void TBSoundDeviceDirect::Stop(unsigned int p_id)
{
    if (p_id == m_first) {
        for (int i = 0; i < CHANNEL_COUNT; i++) {
            if (g_channels[i].m_buffer) {
                unsigned int id = g_loadedSounds[g_channels[i].m_sound].m_id;

                if (id >= m_first && id <= m_first + m_count) {
                    Stop(id);
                }
            }
        }
        return;
    }

    EnterCriticalSection(&g_soundLock);
    CheckChannels();

    SoundChannel* channel = g_channels;

    for (int i = 0; i < CHANNEL_COUNT; channel++, i++) {
        if (p_id & HANDLE_FLAG) {
            channel = &g_channels[p_id ^ HANDLE_FLAG];
            if (channel->m_sound >= 0) {
                p_id = g_loadedSounds[channel->m_sound].m_id;
            }
            i = CHANNEL_COUNT;
        }
        if (channel->m_sound >= 0 && g_loadedSounds[channel->m_sound].m_id == p_id && FindSound(p_id, -1) >= 0) {
            LockChannel(channel);
            if (channel->m_buffer) {
                channel->m_buffer->Stop();
                channel->m_buffer->Release();
                channel->m_buffer = 0;
            }
            if (channel->m_file) {
                fclose(channel->m_file);
                channel->m_file = 0;
            }
            channel->m_streaming = 0;
            channel->m_lock = 0;
            channel->m_sound = -1;
            break;
        }
    }
    LeaveCriticalSection(&g_soundLock);
}

// FUNCTION: RCRACERS 0x0040e410
int TBSoundDeviceDirect::IsPlaying(unsigned int p_id)
{
    CheckChannels();

    SoundChannel* channel = g_channels;

    for (int i = 0; i < CHANNEL_COUNT; channel++, i++) {
        if (p_id & HANDLE_FLAG) {
            channel = &g_channels[p_id ^ HANDLE_FLAG];
            if (channel->m_sound >= 0) {
                return g_loadedSounds[channel->m_sound].m_id;
            }
            break;
        }
        if ((channel->m_sound >= 0 && g_loadedSounds[channel->m_sound].m_id == p_id)
            || (channel->m_sound >= 0 && p_id == m_first && g_loadedSounds[channel->m_sound].m_id > m_first
                && g_loadedSounds[channel->m_sound].m_id <= m_first + m_count)) {
            return 1;
        }
    }
    return 0;
}

// FUNCTION: RCRACERS 0x0040e4d0
int TBSoundDeviceDirect::Load(unsigned int p_id)
{
    if (!m_isPaused && FindSound(p_id, 1) >= 0) {
        return 1;
    }
    return 0;
}

// FUNCTION: RCRACERS 0x0040e500
int TBSoundDeviceDirect::Unload(unsigned int p_id)
{
    int sound;
    SoundChannel * channel;
    long id = p_id;
    channel = g_channels;
    if (id != m_first || m_isStreamed) {
        sound = FindSound(id, 0);
        if (sound < 0) {
            return 0;
        }

        int users = g_loadedSounds[sound].m_users;
        for (long i = 0; i < CHANNEL_COUNT; i++) {
            if (g_channels[i].m_sound == sound) {
                users--;
            }
        }
        if (users > 0) {
            g_loadedSounds[sound].m_users--;
            if (--users > 0) {
                return 0;
            }
        }
        // Second test as in the original: with one user left the first channel is cleared as well
        if (users > 0) {
            if (--users > 0) {
                return 0;
            }
            channel->m_lock = 0;
            channel->m_streaming = 0;
            channel->m_sound = -1;
        }
    }
    for (int j = 0; j < CHANNEL_COUNT; j++, channel++) {
        if (channel->m_sound >= 0 && (g_loadedSounds[channel->m_sound].m_id == id || id == m_first)) {
            LockChannel(channel);
            if (channel->m_buffer) {
                channel->m_buffer->Stop();
                channel->m_buffer->Release();
                channel->m_buffer = 0;
            }
            if (channel->m_file != 0) {
                fclose(channel->m_file);
                channel->m_file = 0;
            }
            channel->m_lock = 0;
            channel->m_streaming = 0;
            channel->m_sound = -1;
        }
    }
    if (id == m_first) {
        for (unsigned int k = 0; k < SOUND_COUNT; k++) {
            FreeSound(&g_loadedSounds[k]);
        }
        return 1;
    }
    FreeSoundAt(sound);
    return 1;
}

// FUNCTION: RCRACERS 0x0040e6c0
int TBSoundDeviceDirect::Pause(int p_pause)
{
    EnterCriticalSection(&g_soundLock);
    if (p_pause != -1) {
        if (!p_pause) {
            if (g_pauseCount) {
                g_pauseCount--;
            }
        } else if (g_pauseCount < g_soundDevices) {
            g_pauseCount++;
        }
        m_isPaused = p_pause;
        if (p_pause) {
            Stop(m_first);
            CheckChannels();
        }
        if (g_pauseCount == g_soundDevices && g_directSound) {
            for (int i = 0; i < SOUND_COUNT; i++) {
                if (g_loadedSounds[i].m_buffer) {
                    g_loadedSounds[i].m_buffer->Release();
                    g_loadedSounds[i].m_buffer = 0;
                }
            }
            StopSoundTimer();
            if (g_directSound) {
                g_directSound->Release();
                g_directSound = 0;
            }
        } else if (g_pauseCount < g_soundDevices && !g_directSound && g_soundDevices && g_window) {
            if (CreateDirectSound()) {
                SetSoundFormat(0, 0, 0);
                for (int c = 0; c < CHANNEL_COUNT; c++) {
                    g_channels[c].m_sound = -1;
                    g_channels[c].m_buffer = 0;
                }
                StartSoundTimer();
                if (g_reloadSounds) {
                    for (int j = 0; j < SOUND_COUNT; j++) {
                        if (g_loadedSounds[j].m_id) {
                            FindSound(g_loadedSounds[j].m_id, 1);
                            g_soundMemory -= g_loadedSounds[j].m_size;
                        }
                    }
                }
            } else {
                if (g_directSound) {
                    g_directSound->Release();
                }
                g_directSound = 0;
                g_lastError = 0xe;
                LeaveCriticalSection(&g_soundLock);
                return g_pauseCount;
            }
        }
    }
    LeaveCriticalSection(&g_soundLock);
    return m_isPaused != 0;
}

// FUNCTION: RCRACERS 0x0040e920
void TBSoundDeviceDirect::Update()
{
    if (g_soundTimerStart && g_soundTimer && g_soundTimerStart + 1000 < timeGetTime()) {
        MessageBoxA(g_window,
                    "The sound timer was started but the timer function never got called.\n"
                    "The timer is being restarted now.",
                    "Timer Error", MB_ICONEXCLAMATION);
        timeKillEvent(g_soundTimer);
        timeEndPeriod(TIMER_PERIOD);
        g_soundTimer = 0;
        g_soundTimerStart = 0;
        StartSoundTimer();
    }
    CheckChannels();
}

// FUNCTION: RCRACERS 0x0040e9f0
int TBSoundDeviceDirect::SetEnabled(int p_enabled)
{
    int previous = m_isEnabled;

    if (!p_enabled) {
        Stop(m_first);
    }
    if (p_enabled >= 0) {
        m_isEnabled = p_enabled;
    }
    return previous;
}

// FUNCTION: RCRACERS 0x0040ea30
char* TBSoundDeviceDirect::GetFileName(unsigned int p_id)
{
    if (p_id == m_first) {
        CopyString(g_soundFileName,
                   m_isStreamed ? "DirectSound Streaming audio device" : "DirectSound audio device");
        return g_soundFileName;
    }
    sprintf(g_soundFileName, "sx_%04d%s", p_id, g_soundExtension);
    return g_soundFileName;
}

// FUNCTION: RCRACERS 0x0040ea80
int TBSoundDeviceDirect::SetVolume(unsigned int p_id, int p_volume)
{
    int previous = 0;

    if (p_id == m_first) {
        previous = m_volume;

        int volume = p_volume < 0 ? 0 : p_volume;

        m_volume = volume > 100 ? 100 : volume;
        p_volume = 100;
    }

    int attenuation = GetAttenuation(p_volume);
    SoundChannel* channel = g_channels;

    for (int i = 0; i < CHANNEL_COUNT; channel++, i++) {
        if (p_id & HANDLE_FLAG) {
            channel = &g_channels[p_id ^ HANDLE_FLAG];
            if (channel->m_sound >= 0) {
                p_id = g_loadedSounds[channel->m_sound].m_id;
            }
            i = CHANNEL_COUNT;
        }
        LockChannel(channel);
        if (channel->m_sound >= 0 && channel->m_buffer) {
            if ((p_id == m_first && !channel->m_streaming) || (m_isStreamed && channel->m_streaming == 1)
                || g_loadedSounds[channel->m_sound].m_id == p_id) {
                channel->m_buffer->SetVolume(attenuation);
            }
        }
        channel->m_lock = 0;
    }
    return previous;
}

// FUNCTION: RCRACERS 0x0040ebe0
int TBSoundDeviceDirect::SetPan(unsigned int p_id, int p_pan)
{
    p_pan = GetPanValue(p_pan);

    SoundChannel* channel = g_channels;

    for (int i = 0; i < CHANNEL_COUNT; channel++, i++) {
        if (p_id & HANDLE_FLAG) {
            channel = &g_channels[p_id ^ HANDLE_FLAG];
            if (channel->m_sound >= 0) {
                p_id = g_loadedSounds[channel->m_sound].m_id;
            }
            i = CHANNEL_COUNT;
        }
        LockChannel(channel);
        if (channel->m_sound >= 0 && channel->m_buffer) {
            if ((p_id == m_first && !channel->m_streaming) || (m_isStreamed && channel->m_streaming == 1)
                || g_loadedSounds[channel->m_sound].m_id == p_id) {
                channel->m_buffer->SetPan(p_pan);
            }
        }
        channel->m_lock = 0;
    }
    return p_pan;
}

// FUNCTION: RCRACERS 0x0040ed00
int TBSoundDeviceDirect::SetFrequency(unsigned int p_id, int p_frequency)
{
    p_frequency = ClampFrequency(p_frequency);

    SoundChannel* channel = g_channels;

    for (int i = 0; i < CHANNEL_COUNT; channel++, i++) {
        if (p_id & HANDLE_FLAG) {
            channel = &g_channels[p_id ^ HANDLE_FLAG];
            if (channel->m_sound >= 0) {
                p_id = g_loadedSounds[channel->m_sound].m_id;
            }
            i = CHANNEL_COUNT;
        }
        LockChannel(channel);
        if (channel->m_sound >= 0 && (p_id == m_first || g_loadedSounds[channel->m_sound].m_id == p_id)
            && channel->m_buffer) {
            channel->m_buffer->SetFrequency(p_frequency);
        }
        channel->m_lock = 0;
    }
    return p_frequency;
}

// FUNCTION: RCRACERS 0x0040ee00
int TBSoundDeviceDirect::FindSound(unsigned int p_id, int p_mode)
{
    int users = 0;
    int sound = -1;

    for (int i = 0; i < SOUND_COUNT; i++) {
        if (g_loadedSounds[i].m_id == p_id) {
            if (p_mode > 0) {
                g_loadedSounds[i].m_users++;
            } else if (p_mode < 0) {
                if (g_loadedSounds[i].m_users) {
                    g_loadedSounds[i].m_users--;
                }
                if (!g_loadedSounds[i].m_users) {
                    Unload(p_id);
                    i = -1;
                }
            }
            if (p_mode != 1 || g_loadedSounds[i].m_buffer) {
                return i;
            }
            sound = i;
            users = g_loadedSounds[i].m_users - 1;
            break;
        }
        if (sound < 0 && !g_loadedSounds[i].m_id) {
            sound = i;
        }
    }

    if (sound >= 0 && p_mode > 0) {
        char* name = GetFileName(p_id);

        if (name && CreateBuffer(name, &g_loadedSounds[sound].m_buffer, &g_loadedSounds[sound].m_size)) {
            g_loadedSounds[sound].m_id = p_id;
            g_loadedSounds[sound].m_users = users ? users : 1;
            g_soundMemory += g_loadedSounds[sound].m_size;
            return sound;
        }
    }
    return -1;
}

// FUNCTION: RCRACERS 0x0040ef30
void TBSoundDeviceDirect::CheckChannels()
{
    SoundChannel* channel = g_channels;

    for (int i = 0; i < CHANNEL_COUNT; i++, channel++) {

        if (channel->m_sound >= 0) {
            DWORD status;

            if (!channel->m_file && channel->m_streaming != 1) {
                if (channel->m_buffer && !channel->m_streaming) {
                    channel->m_buffer->GetStatus(&status);
                } else {
                    status = 0;
                }
            } else {
                status = DSBSTATUS_PLAYING;
            }
            if (!(status & DSBSTATUS_PLAYING)) {
                FindSound(g_loadedSounds[channel->m_sound].m_id, -1);
                LockChannel(channel);
                if (channel->m_buffer) {
                    channel->m_buffer->Release();
                    channel->m_buffer = 0;
                }
                if (channel->m_file) {
                    fclose(channel->m_file);
                    channel->m_file = 0;
                }
                channel->m_streaming = 0;
                channel->m_sound = -1;
                channel->m_lock = 0;
            }
        }
    }
    OnStreamed(0);
}

// FUNCTION: RCRACERS 0x0040f020
int TBSoundDeviceDirect::CreateBuffer(const char* p_name, IDirectSoundBuffer** p_buffer, int* p_size)
{
    if (!p_name || !p_buffer) {
        return 0;
    }
    *p_buffer = 0;

    WaveData* wave = (WaveData*) g_track.LoadFile(-1, p_name, 0);
    bool isRead = false;

    if (!wave) {
        wave = (WaveData*) g_resources.Find(p_name, 0);
        isRead = false;
        if (!wave) {
            wave = ReadWave(p_name, 0);
            isRead = true;
            if (!wave) {
                return 0;
            }
        }
    }

    DWORD flags = 0;

    if (g_useFrequency) {
        flags = DSBCAPS_CTRLFREQUENCY;
    }
    if (g_usePan) {
        flags |= DSBCAPS_CTRLPAN;
    }
    flags |= DSBCAPS_CTRLVOLUME | DSBCAPS_STATIC;

    WAVEFORMATEX format;
    DSBUFFERDESC description;

    description.dwSize = sizeof(description);
    description.dwFlags = flags;
    description.dwBufferBytes = wave->m_size;
    description.dwReserved = 0;
    description.lpwfxFormat = &format;
    format.wFormatTag = wave->m_formatTag;
    format.nChannels = wave->m_channels;
    format.nSamplesPerSec = wave->m_rate;
    format.nAvgBytesPerSec = wave->m_bytesPerSecond;
    format.nBlockAlign = wave->m_blockAlign;
    format.wBitsPerSample = wave->m_bits;
    format.cbSize = 0;
    if (g_directSound->CreateSoundBuffer(&description, p_buffer, 0) == 0 && *p_buffer) {
        void* data;
        DWORD length;

        if ((*p_buffer)->Lock(0, wave->m_size, &data, &length, 0, 0, 0)) {
            if (isRead) {
                FreeMemory(wave);
            }
            (*p_buffer)->Release();
            *p_buffer = 0;
            return 0;
        }
        memcpy(data, wave->m_data, length);
        if (p_size) {
            *p_size = wave->m_size;
        }
        if (isRead) {
            FreeMemory(wave);
        }
        (*p_buffer)->Unlock(data, length, 0, 0);
        return 1;
    }
    if (isRead) {
        FreeMemory(wave);
    }
    return 0;
}

// FUNCTION: RCRACERS 0x0040f1e0
int TBSoundDeviceDirect::Stream(int p_channel, int p_mode)
{
    EnterCriticalSection(&g_soundLock);

    SoundChannel* channel = &g_channels[p_channel];

    if (channel->m_buffer && channel->m_sound >= 0) {
        LockChannel(channel);

        FILE* file = channel->m_file;
        int position = 0;
        DWORD size;
        DWORD play;
        DWORD length; // also takes the write cursor of GetCurrentPosition

        if (!file && p_mode != 2) {
            char* name = GetSoundFileName(g_loadedSounds[channel->m_sound].m_id);
            char path[300];
            WaveData head;

            if (!name) {
                goto unlock;
            }
            FindFile(name, path, &position, 0);
            file = fopen(path, "rb");
            if (!file) {
                goto unlock;
            }
            fseek(file, position, SEEK_SET);
            fread(&head, 1, 0x2c, file);
            size = head.m_size;
            if (head.m_tag == TAG_PACKED) {
                channel->m_isPacked = 1;
            }
        } else if (channel->m_buffer) {
            int elapsed;

            if (channel->m_playPosition < 0) {
                elapsed = channel->m_bytesPerSecond / 2;
            } else {
                channel->m_buffer->GetCurrentPosition(&play, &length);
                elapsed = play - channel->m_playPosition;
                if (elapsed < 0) {
                    elapsed += STREAM_SIZE;
                }
            }
            size = (DWORD) elapsed * 125 / 100;
            if (size >= STREAM_SIZE) {
                size = STREAM_SIZE;
            }
        }

        if (channel->m_buffer) {
            channel->m_buffer->GetCurrentPosition(&play, &length);
            if (file == channel->m_file) {
                position = channel->m_writePosition;

                int space = play - position;

                if (space <= 0) {
                    space += STREAM_SIZE;
                }
                if (size > (DWORD) space) {
                    size = space;
                }
                if (size < 0x1000) {
                    channel->m_lock = 0;
                    LeaveCriticalSection(&g_soundLock);
                    return 0;
                }
            }
            size &= ~3;

            void* data;
            void* wrapped;
            DWORD wrappedLength;

            if (channel->m_buffer->Lock(position, size, &data, &length, &wrapped, &wrappedLength, 0)) {
                if (!channel->m_file) {
                    fclose(file);
                }
                channel->m_lock = 0;
            } else {
                if (!file) {
                    memset(data, 0x80, length);
                    if (wrapped) {
                        memset(wrapped, 0x80, wrappedLength);
                    }
                } else if (length + wrappedLength > (DWORD) channel->m_bytesLeft) {
                    if (!channel->m_loopStart) {
                        memset(data, 0x80, length);
                        if (wrapped) {
                            memset(wrapped, 0x80, wrappedLength);
                        }
                    }
                    size = channel->m_bytesLeft;
                    size -= ReadStream(&channel->m_state, data, size < length ? size : length, file,
                                       channel->m_isPacked);
                    if (size && wrapped) {
                        ReadStream(&channel->m_state, wrapped, size, file, channel->m_isPacked);
                    }
                    if (channel->m_loopStart) {
                        fseek(file, channel->m_loopStart, SEEK_SET);
                        fread(&size, 4, 1, file);
                        if (channel->m_isPacked) {
                            channel->m_state.m_unk0x10 = 0;
                            channel->m_state.m_unk0x14 = 0;
                            channel->m_state.m_unk0x18 = 0;
                            channel->m_state.m_unk0x1c = 0;
                            channel->m_state.m_unk0x1e = 0;
                            channel->m_state.m_step = 7;
                            channel->m_state.m_index = 0;
                        }
                        if (length > (DWORD) channel->m_bytesLeft) {
                            ReadStream(&channel->m_state, (char*) data + channel->m_bytesLeft,
                                       length - channel->m_bytesLeft, file, channel->m_isPacked);
                            if (wrapped) {
                                ReadStream(&channel->m_state, wrapped, wrappedLength, file, channel->m_isPacked);
                            }
                        } else if (wrapped && length + wrappedLength > (DWORD) channel->m_bytesLeft) {
                            ReadStream(&channel->m_state, (char*) wrapped + channel->m_bytesLeft - length,
                                       wrappedLength - channel->m_bytesLeft + length, file, channel->m_isPacked);
                        }
                        channel->m_bytesLeft += size;
                    }
                } else {
                    length = ReadStream(&channel->m_state, data, length, file, channel->m_isPacked);
                    if (wrapped) {
                        wrappedLength =
                            ReadStream(&channel->m_state, wrapped, wrappedLength, file, channel->m_isPacked);
                    }
                }
                channel->m_buffer->Unlock(data, length, wrapped, wrappedLength);
                channel->m_writePosition += length + wrappedLength;
                if (channel->m_writePosition >= STREAM_SIZE) {
                    channel->m_writePosition -= STREAM_SIZE;
                }
                if (!file) {
                    int played = play - channel->m_playPosition;

                    if (played < 0) {
                        played += STREAM_SIZE;
                    }
                    channel->m_bytesLeft -= played;
                    if (channel->m_bytesLeft <= 0) {
                        channel->m_streaming = 2;
                    }
                } else if (channel->m_file) {
                    channel->m_bytesLeft -= length + wrappedLength;
                    if (channel->m_bytesLeft <= 0) {
                        fclose(channel->m_file);
                        channel->m_file = 0;
                        channel->m_bytesLeft = position - play;
                        if (channel->m_bytesLeft < 0) {
                            channel->m_bytesLeft += STREAM_SIZE;
                        }
                    }
                } else {
                    fclose(file);
                }
                NotifySoundStreamed(g_loadedSounds[channel->m_sound].m_id, 0);
                channel->m_playPosition = play;
                channel->m_lock = 0;
                LeaveCriticalSection(&g_soundLock);
                return 1;
            }
        }
    }
    goto leave;

unlock:
    channel->m_lock = 0;
leave:
    LeaveCriticalSection(&g_soundLock);
    return 0;
}

// FUNCTION: RCRACERS 0x0040f6d0
int ReadStream(AdpcmState* p_state, void* p_target, int p_size, FILE* p_file, int p_isPacked)
{
    if (!p_isPacked) {
        return fread(p_target, 1, p_size, p_file);
    }
    p_state->m_targetSize = p_size;
    p_state->m_sourceSize = p_size / (p_state->m_bits / 4);
    p_state->m_target = p_target;
    if ((unsigned int) p_state->m_sourceSize > UNPACK_SIZE) {
        Trace("TBSoundDeviceDirect::ReadStream(): pCompressBuffer is not big enough.");
        FreeMemory(g_unpackBuffer);
        g_unpackBuffer = AllocMemory(p_state->m_sourceSize, 0);
    }
    p_state->m_source = g_unpackBuffer;
    if (p_state->m_sourceSize != (int) fread(p_state->m_source, 1, p_state->m_sourceSize, p_file)) {
        return 0;
    }
    UnpackAdpcm(p_state, p_size);
    return p_size;
}

// FUNCTION: RCRACERS 0x0040f790
void CALLBACK SoundTimer(UINT p_timer, UINT p_message, DWORD p_user, DWORD p_first, DWORD p_second)
{
    if (!g_isInSoundTimer) {
        g_isInSoundTimer = 1;
        g_soundTimerStart = 0;
        for (int i = 0; i < CHANNEL_COUNT; i++) {
            SoundChannel* channel = &g_channels[i];

            if (channel->m_sound >= 0 && (channel->m_file || channel->m_streaming) && !channel->m_lock) {
                TBSoundDeviceDirect* device = dynamic_cast<TBSoundDeviceDirect*>(
                    FindSoundDevice(g_loadedSounds[channel->m_sound].m_id));

                if (device) {
                    device->Stream(i, 2);
                }
            }
        }
        g_isInSoundTimer = 0;
    }
}

// FUNCTION: RCRACERS 0x0040f830
int TBSoundDeviceDirectStream::Play(unsigned int p_id, unsigned int p_priority, unsigned int p_flags, int p_pan,
                                    int p_volume, int p_frequency)
{
    if (!g_soundTimer) {
        return 0;
    }
    CheckChannels();
    if (p_id == m_first || m_isPaused || !m_isEnabled) {
        return 0;
    }
    if (GetAttenuation(p_volume) < -5000) {
        return 0;
    }
    if (p_flags & 4) {
        for (int i = 0; i < CHANNEL_COUNT; i++) {
            if (g_channels[i].m_sound >= 0 && g_loadedSounds[g_channels[i].m_sound].m_id == p_id) {
                return 0;
            }
        }
    }

    SoundChannel* channel = 0;
    SoundChannel* weakest = 0;
    int index;
    int weakestIndex;
    int lowest = p_priority;

    for (int i = 0; i < CHANNEL_COUNT; i++) {
        if (g_channels[i].m_sound < 0) {
            channel = &g_channels[i];
            index = i;
            break;
        }
        if (g_channels[i].m_priority <= lowest) {
            weakest = &g_channels[i];
            lowest = weakest->m_priority;
            weakestIndex = i;
        }
    }
    if (!channel) {
        if (!weakest) {
            return 0;
        }
        if (lowest >= p_priority && (p_flags & 1)) {
            return 0;
        }
        channel = weakest;
        index = weakestIndex;
    }
    if (channel->m_buffer) {
        Stop(index | HANDLE_FLAG);
    }

    int sound = FindSound(p_id, 0);
    int j = 0;

    if (sound < 0) {
        for (; sound < 0 && j < SOUND_COUNT; j++) {
            if (!g_loadedSounds[j].m_id) {
                sound = j;
            }
        }
        if (sound < 0) {
            return 0;
        }
    }

    char* name = GetFileName(p_id);

    if (!name) {
        return 0;
    }

    WaveData* wave = ReadWave(name, 1);

    if (!wave) {
        return 0;
    }

    char path[300];
    int offset;

    FindFile(name, path, &offset, 0);

    DWORD flags = 0;

    if (g_useFrequency) {
        flags = DSBCAPS_CTRLFREQUENCY;
    }
    if (g_usePan) {
        flags |= DSBCAPS_CTRLPAN;
    }
    flags |= DSBCAPS_CTRLVOLUME;

    WAVEFORMATEX format;
    DSBUFFERDESC description;

    description.dwSize = sizeof(description);
    description.dwFlags = flags;
    description.dwBufferBytes = STREAM_SIZE;
    description.dwReserved = 0;
    description.lpwfxFormat = &format;
    format.wFormatTag = wave->m_formatTag;
    format.nChannels = wave->m_channels;
    format.nSamplesPerSec = wave->m_rate;
    format.nAvgBytesPerSec = wave->m_bytesPerSecond;
    format.nBlockAlign = wave->m_blockAlign;
    format.wBitsPerSample = wave->m_bits;
    format.cbSize = 0;
    if (g_directSound->CreateSoundBuffer(&description, &channel->m_buffer, 0) == 0 && channel->m_buffer) {
        channel->m_buffer->SetVolume(GetAttenuation(p_volume));
        channel->m_buffer->SetPan(GetPanValue(p_pan));
        channel->m_buffer->SetFrequency(ClampFrequency(p_frequency));
        EnterCriticalSection(&g_soundLock);
        channel->m_lock = 1;
        channel->m_file = fopen(path, "rb");
        channel->m_bytesLeft = wave->m_size;
        channel->m_writePosition = 0;
        channel->m_playPosition = -1;
        channel->m_bytesPerSecond = wave->m_bytesPerSecond;
        channel->m_loopStart = 0;
        memset(&channel->m_state, 0, sizeof(channel->m_state));
        channel->m_state.m_bits = wave->m_bits;
        channel->m_state.m_step = 7;
        channel->m_isPacked = wave->m_tag == TAG_PACKED;
        channel->m_sound = sound;
        channel->m_streaming = 1;
        g_loadedSounds[sound].m_id = p_id;
        g_loadedSounds[sound].m_users++;
        channel->m_priority = p_priority;
        fseek(channel->m_file, offset + 0x2c, SEEK_SET);
        if (p_flags & 2) {
            channel->m_loopStart = ftell(channel->m_file) - 4;
        }
        FreeMemory(wave);
        channel->m_lock = 2;
        if (Stream(index, 2) && channel->m_buffer->Play(0, 0, DSBPLAY_LOOPING) == 0) {
            channel->m_lock = 0;
            LeaveCriticalSection(&g_soundLock);
            return index | HANDLE_FLAG;
        }
        channel->m_buffer->Release();
        fclose(channel->m_file);
        LockChannel(channel);
        channel->m_buffer = 0;
        channel->m_file = 0;
        channel->m_streaming = 0;
        channel->m_lock = 0;
        FindSound(p_id, -1);
        channel->m_sound = -1;
        LeaveCriticalSection(&g_soundLock);
        return 0;
    }
    FreeMemory(wave);
    channel->m_lock = 0;
    return 0;
}
