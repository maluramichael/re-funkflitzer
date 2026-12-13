// passes the calls for a sound on to the device that owns it, -1 = every device
// NO-EH (the original has no unwind tables here)
#include "chaos/misc/error.h"
#include "chaos/sound/device.h"
#include "chaos/sound/dispatch.h"

int PauseSound(int p_sound, int p_pause); // 0x440b70
void ReleaseSoundDevices();               // 0x4409c0

extern TBSoundDevice* g_soundDeviceList; // 0x10dd520

// FUNCTION: RCRACERS 0x004409c0
void ReleaseSoundDevices()
{
    TBSoundDevice* next;

    for (TBSoundDevice* device = g_soundDeviceList; device; device = next) {
        next = device->m_next;
        device->Release();
    }
}

// FUNCTION: RCRACERS 0x004409e0
TBSoundDevice* FindSoundDevice(unsigned int p_id)
{
    TBSoundDevice* device;

    for (device = g_soundDeviceList; device; device = device->m_next) {
        if (device->m_first <= p_id && device->m_first + device->m_count >= p_id) {
            break;
        }
    }

    if (!device) {
        g_lastError = 0xf;
    }

    return device;
}

// FUNCTION: RCRACERS 0x00440a20
int PlayDeviceSound(unsigned int p_id, unsigned int p_priority, unsigned int p_flags, int p_pan, int p_volume,
                    int p_frequency)
{
    TBSoundDevice* device = FindSoundDevice(p_id);

    if (!device) {
        return 0;
    }

    return device->Play(p_id, p_priority, p_flags, p_pan, p_volume, p_frequency);
}

// FUNCTION: RCRACERS 0x00440a60
void StopDeviceSound(int p_id)
{
    if (p_id == -1) {
        for (TBSoundDevice* device = g_soundDeviceList; device; device = device->m_next) {
            device->Stop(device->m_first);
        }
    }
    else {
        TBSoundDevice* device = FindSoundDevice(p_id);

        if (device) {
            device->Stop(p_id);
        }
    }
}

// FUNCTION: RCRACERS 0x00440aa0
int IsDeviceSoundPlaying(unsigned int p_id)
{
    TBSoundDevice* device = FindSoundDevice(p_id);

    if (!device) {
        return 0;
    }

    return device->IsPlaying(p_id);
}

// FUNCTION: RCRACERS 0x00440ac0
int UnloadDeviceSound(int p_id)
{
    if (p_id == -1) {
        for (TBSoundDevice* device = g_soundDeviceList; device; device = device->m_next) {
            device->Unload(device->m_first);
        }

        return 1;
    }

    TBSoundDevice* device = FindSoundDevice(p_id);

    if (device) {
        return device->Unload(p_id);
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00440b10
int SetDeviceEnabled(int p_id, int p_enabled)
{
    if (p_id == -1) {
        for (TBSoundDevice* device = g_soundDeviceList; device; device = device->m_next) {
            device->SetEnabled(p_enabled);
        }

        return 0;
    }

    TBSoundDevice* device = FindSoundDevice(p_id);

    if (device) {
        return device->SetEnabled(p_enabled);
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00440b50
int SetDeviceVolume(unsigned int p_id, int p_volume)
{
    TBSoundDevice* device = FindSoundDevice(p_id);

    if (!device) {
        return 0;
    }

    return device->SetVolume(p_id, p_volume);
}

// FUNCTION: RCRACERS 0x00440b70
int PauseSound(int p_sound, int p_pause)
{
    if (p_sound == -1) {
        for (TBSoundDevice* device = g_soundDeviceList; device; device = device->m_next) {
            device->Pause(p_pause);
        }

        return 0;
    }

    TBSoundDevice* device = FindSoundDevice(p_sound);

    if (device) {
        return device->Pause(p_pause);
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00440bb0
char* GetSoundFileName(unsigned int p_id)
{
    TBSoundDevice* device = FindSoundDevice(p_id);

    if (!device) {
        return 0;
    }

    return device->GetFileName(p_id);
}

// FUNCTION: RCRACERS 0x00440bd0
void NotifySoundStreamed(unsigned int p_id, int p_value)
{
    TBSoundDevice* device = FindSoundDevice(p_id);

    if (device) {
        device->OnStreamed(p_value);
    }
}
