#ifndef SOUND_DEVICE_H
#define SOUND_DEVICE_H

// a range of sound numbers and who plays them, name from the RTTI of the original, SIZE 0x10
// VTABLE: RCRACERS 0x00463758
class TBSoundDevice {
public:
    TBSoundDevice();  // 0x440dc0, links itself into the list of devices
    ~TBSoundDevice(); // 0x440df0

    virtual void Release() {}
    // returns a handle of the channel, 0 = not played
    virtual int Play(unsigned int p_id, unsigned int p_priority, unsigned int p_flags, int p_pan, int p_volume,
                     int p_frequency)
    {
        return 0;
    }
    virtual void Stop(unsigned int p_id) {}
    virtual void Update() {}
    virtual int Load(unsigned int p_id) { return 0; }
    virtual int Unload(unsigned int p_id) { return 0; }
    virtual int IsPlaying(unsigned int p_id) { return 0; }
    virtual int SetEnabled(int p_enabled) { return 0; }
    virtual int Pause(int p_pause) { return 0; }
    virtual int SetVolume(unsigned int p_id, int p_volume) { return 0; }
    virtual int SetPan(unsigned int p_id, int p_pan) { return 0; }
    virtual int SetFrequency(unsigned int p_id, int p_frequency) { return 0; }
    virtual int GetValue(int p_id) { return 0; }
    virtual void OnStreamed(int p_value) {}
    virtual char* GetFileName(unsigned int p_id) { return 0; }

    TBSoundDevice* m_next; // 0x04
    unsigned int m_first;  // 0x08, its own number, the sounds follow it
    int m_count;           // 0x0c
};

// who plays sound p_id, 0 = nobody
TBSoundDevice* FindSoundDevice(unsigned int p_id); // 0x4409e0
char* GetSoundFileName(unsigned int p_id);         // 0x440bb0
void NotifySoundStreamed(unsigned int p_id, int p_value); // 0x440bd0

// the head of a wave file as the game keeps it, the samples follow it
struct WaveData {
    int m_tag;                     // 0x00, "TBW1" = packed
    char m_unk0x04[0x10];          // 0x04
    unsigned short m_formatTag;    // 0x14, from here like WAVEFORMATEX
    unsigned short m_channels;     // 0x16
    unsigned int m_rate;           // 0x18
    unsigned int m_bytesPerSecond; // 0x1c
    unsigned short m_blockAlign;   // 0x20
    unsigned short m_bits;         // 0x22
    int m_unk0x24;                 // 0x24
    unsigned int m_size;           // 0x28
    unsigned char m_data[1];       // 0x2c
};

WaveData* ReadWave(const char* p_name, int p_headOnly); // 0x440bf0
// the path of a file of the game, p_offset = where it starts inside that file
bool FindFile(const char* p_name, char* p_path, int* p_offset, int* p_size); // 0x43b480

// the state of the unpacking of a "TBW1" sound, SIZE 0x28
struct AdpcmState {
    void* m_source;   // 0x00
    void* m_target;   // 0x04
    int m_sourceSize; // 0x08
    int m_targetSize; // 0x0c
    int m_unk0x10;    // 0x10
    int m_unk0x14;    // 0x14
    int m_unk0x18;    // 0x18
    short m_unk0x1c;  // 0x1c
    short m_unk0x1e;  // 0x1e
    short m_step;     // 0x20
    short m_index;    // 0x22
    short m_bits;     // 0x24
};

int __cdecl UnpackAdpcm(AdpcmState* p_state, int p_size); // 0x4414d0
void __cdecl Trace(const char* p_format, ...);            // 0x4033d0, empty

#endif
