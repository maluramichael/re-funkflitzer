// the list of the sound devices
// NO-EH (the original has no unwind tables here)
#include "chaos/sound/device.h"

#include <string.h>

// GLOBAL: RCRACERS 0x010dd520
TBSoundDevice* g_soundDeviceList;

// FUNCTION: RCRACERS 0x00440dc0
TBSoundDevice::TBSoundDevice()
{
    memset(&m_next, 0, 0xc);
    m_next = g_soundDeviceList;
    g_soundDeviceList = this;
}

// FUNCTION: RCRACERS 0x00440df0
TBSoundDevice::~TBSoundDevice()
{
    if (g_soundDeviceList == this) {
        g_soundDeviceList = m_next;
        return;
    }

    for (TBSoundDevice* device = g_soundDeviceList; device; device = device->m_next) {
        if (device->m_next == this) {
            device->m_next = m_next;
            break;
        }
    }
}
