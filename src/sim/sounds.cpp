// the sounds a track places in the world
#include "sim/grid.h"
#include "sim/script.h"
#include "sim/sounds.h"
#include "sim/track.h"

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
