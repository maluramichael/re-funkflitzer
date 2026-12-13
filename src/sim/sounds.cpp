// the sounds a track places in the world
#include "sim/grid.h"
#include "sim/script.h"
#include "sim/sounds.h"
#include "sim/track.h"

// GLOBAL: RCRACERS 0x010d4870
int g_soundFrames;

// GLOBAL: RCRACERS 0x010d4874
TrackSound* g_playingSounds;

// GLOBAL: RCRACERS 0x010da93c
int g_soundVolume;

// which sound of the list is being started, the sound code reads it
// GLOBAL: RCRACERS 0x010d4880
int g_soundObject;

// FUNCTION: RCRACERS 0x0041adf0
int TrackSound::GetValue(int p_id)
{
    int result = 0;

    switch (p_id) {
    case 700:
        return (m_flags & 1) == 1;
    case 701:
        return (m_flags & 2) == 2;
    case 702:
        return (m_flags & 4) == 4;
    case 703:
        result = m_volume;
        break;
    }

    return result;
}

// FUNCTION: RCRACERS 0x0041ae60
void TrackSound::SetValue(int p_id, int p_value)
{
    switch (p_id) {
    case 701:
        SetPlaying(p_value);
        break;
    case 703:
        SetVolume(p_value);
        break;
    }
}

// FUNCTION: RCRACERS 0x0041ae90
void TrackSound::SetPlaying(int p_playing)
{
    if ((m_flags & 1) == 1) {
        if (p_playing) {
            if (!(m_flags & 2)) {
                Stop();
                m_flags |= 2;
                Play(0);
            }

            return;
        }

        Stop();
        m_flags &= ~2;
    } else if (p_playing) {
        m_flags |= 2;
    } else {
        m_flags &= ~2;
    }
}

// 0 to 100
inline int Percent(int p_value)
{
    if (p_value >= 100) {
        return 100;
    }

    return p_value > 0 ? p_value : 0;
}

// FUNCTION: RCRACERS 0x0041aef0
void TrackSound::SetVolume(int p_volume)
{
    m_flags |= 8;

    m_volume = Percent(p_volume);
}

// FUNCTION: RCRACERS 0x0041af20
void TrackSound::SetPoint(int p_point)
{
    m_flags |= 4;
    m_point = p_point;
}

inline void Copy(Vector3& p_result, const Vector3& p_vector)
{
    p_result.x = p_vector.x;
    p_result.y = p_vector.y;
    p_result.z = p_vector.z;
}

// FUNCTION: RCRACERS 0x0041af40
void TrackSound::Update(const SoundParams* p_params)
{
    if ((m_flags & 1) == 1 && (m_flags & 2) == 2) {
        SoundParams params;

        if (!p_params) {
            params.m_loop = (m_flags >> 1) & 1;
            params.m_unk0x04 = 100;
            params.m_unk0x08 = 0;
            params.m_volume = m_volume;
            p_params = &params;
        }

        if ((m_flags & 4) && m_point) {
            Vector3 position;
            Copy(position, *g_script.GetPoint(m_point));
            position.z = g_track.m_grid->GetHeight(position);
            ScaleVolume(position, (SoundParams*) p_params);
        }

        g_soundObject = this - g_trackSounds.m_sounds;
        UpdateSound(m_sound, p_params);
        g_soundObject = 0;
    }
}

// FUNCTION: RCRACERS 0x0041b020
SoundParams* ScaleVolume(const Vector3& p_position, SoundParams* p_params)
{
    int volume = GetLoudness(p_position);
    volume *= p_params->m_volume;
    p_params->m_volume = volume / 100;
    return p_params;
}

// FUNCTION: RCRACERS 0x0041b050
void TrackSound::Play(const SoundParams* p_params)
{
    if ((m_flags & 1) == 1) {
        return;
    }

    SoundParams params;

    if (!p_params) {
        params.m_loop = (m_flags >> 1) & 1;
        params.m_unk0x04 = 100;
        params.m_unk0x08 = 0;
        params.m_volume = m_volume;
        p_params = &params;
    }

    if ((m_flags & 4) && m_point) {
        Vector3 position;
        Copy(position, *g_script.GetPoint(m_point));
        position.z = g_track.m_grid->GetHeight(position);
        ScaleVolume(position, (SoundParams*) p_params);
    }

    g_soundObject = this - g_trackSounds.m_sounds;
    StartSound(m_sound, p_params);
    g_soundObject = 0;

    m_next = g_playingSounds;
    g_playingSounds = this;
    m_unk0x0c = 0;
    m_flags |= 1;
}

// FUNCTION: RCRACERS 0x0041b140
void TrackSound::Remove()
{
    if ((m_flags & 1) == 1) {
        if (g_playingSounds == this) {
            g_playingSounds = m_next;
        } else {
            for (TrackSound* sound = g_playingSounds; sound; sound = sound->m_next) {
                if (sound->m_next == this) {
                    sound->m_next = m_next;
                    break;
                }
            }
        }

        m_next = 0;
        m_flags &= ~1;
    }
}

// FUNCTION: RCRACERS 0x0041b1a0
void TrackSound::Stop()
{
    if ((m_flags & 1) == 1) {
        StopSound(m_sound);
        Remove();
    }
}

// FUNCTION: RCRACERS 0x0041b1c0
void TrackSound::Step()
{
    if ((m_flags & 1) == 1) {
        if ((m_flags & 2) == 2) {
            Update(0);
        } else if (IsSoundIdle(m_sound)) {
            Remove();
        }
    }
}

// FUNCTION: RCRACERS 0x0041b200
void TrackSoundList::Reset()
{
    g_playingSounds = 0;
    g_soundFrames = 0;
}

// FUNCTION: RCRACERS 0x0041b210
void TrackSoundList::Step()
{
    TrackSound* sound = g_playingSounds;

    while (sound) {
        TrackSound* next = sound->m_next;
        sound->Step();
        sound = next;
    }

    g_soundFrames++;
}

// FUNCTION: RCRACERS 0x0041b240
void TrackSoundList::RestartLoops()
{
    if (g_soundVolume && g_track.m_model && g_trackSounds.m_sounds) {
        TrackSound* sound = g_playingSounds;

        while (sound) {
            int loop = -sound->m_sound;
            TrackSound* next = sound->m_next;

            if ((sound->m_flags & 2) == 2 && IsSoundIdle(loop)) {
                SoundParams params;
                params.m_loop = 1;
                params.m_unk0x04 = 100;
                params.m_unk0x08 = 0;
                params.m_volume = sound->m_volume;

                g_soundObject = sound - g_trackSounds.m_sounds;
                StartSound(loop, &params);
                g_soundObject = 0;
            }

            sound = next;
        }
    }
}
