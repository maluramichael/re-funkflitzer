#ifndef SOUNDS_H
#define SOUNDS_H

#include "math/vector3.h"

// how a sound is played, name invented
struct SoundParams {
    int m_loop;    // 0x00
    int m_unk0x04; // 0x04, 100
    int m_unk0x08; // 0x08
    int m_volume;  // 0x0c, percent
};

extern SoundParams g_defaultSound; // 0x469200, looping at full volume

// sound p_sound of the game, p_params 0 = defaults
int StartSound(int p_sound, const void* p_params);                             // 0x40cc80
int StartSoundAt(int p_sound, const Vector3& p_position, const void* p_params); // 0x40cca0
// true for sound 0
bool IsSoundIdle(int p_sound);                                 // 0x40ca70
void StopSound(int p_sound);                                   // 0x40ca90
bool UpdateSound(int p_sound, const SoundParams* p_params);    // 0x40cba0
// quieter the farther away p_position is
SoundParams* ScaleVolume(const Vector3& p_position, SoundParams* p_params); // 0x41b020
// percent of the full volume at which p_position is heard
int GetLoudness(const Vector3& p_position); // 0x412bc0

// one sound of a track that the scripts control, name invented, SIZE 0x1c
struct TrackSound {
    // the properties 700 to 703 of the scripts
    int GetValue(int p_id);
    void SetValue(int p_id, int p_value);
    void SetPlaying(int p_playing);
    void SetVolume(int p_volume);
    void SetPoint(int p_point);
    void Update(const SoundParams* p_params);
    void Play(const SoundParams* p_params); // 0x41b050
    void Stop();                            // 0x41b1a0
    void Remove();                          // 0x41b140, from the started sounds
    void Step();                            // 0x41b1c0

    int m_sound;          // 0x00
    int m_unk0x04;        // 0x04
    unsigned int m_flags; // 0x08, 1 = started, 2 = wanted, 4 = at a point, 8 = volume set
    int m_unk0x0c;        // 0x0c
    int m_point;          // 0x10, script reference to the point it comes from
    int m_volume;         // 0x14, percent
    TrackSound* m_next;   // 0x18, of the started sounds
};

struct TrackSoundList {
    void Reset();        // 0x41b200
    void Step();         // 0x41b210
    static void RestartLoops(); // 0x41b240

    TrackSound* m_sounds; // 0x00
    int m_count;          // 0x04
};

extern TrackSoundList g_trackSounds; // 0x10d4878

extern int g_soundFrames;          // 0x10d4870
extern TrackSound* g_playingSounds; // 0x10d4874
extern int g_soundVolume;          // 0x10da93c, percent, 0 = no effects

#endif
