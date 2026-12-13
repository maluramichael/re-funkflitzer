#include <string.h>
#include <windows.h>
#include <mmsystem.h>

#include "chaos/sound/cdvolume.h"

// GLOBAL: RCRACERS 0x00469210
int g_cdDevice = -1;

// GLOBAL: RCRACERS 0x00471b40
MIXERCONTROLDETAILS g_cdDetails;

// GLOBAL: RCRACERS 0x00471b58
MIXERCONTROLDETAILS_UNSIGNED g_cdValue;

// GLOBAL: RCRACERS 0x00471b84
float g_cdVolume;

// GLOBAL: RCRACERS 0x00471b88
float g_cdOriginalVolume;

// GLOBAL: RCRACERS 0x00471b8c
unsigned char g_cdIsOpen;

// GLOBAL: RCRACERS 0x00471b94
unsigned char g_cdUsesMixer;

// FUNCTION: RCRACERS 0x0040d660
float CDVolume::Get()
{
    unsigned int volume;

    if (!g_cdIsOpen) {
        return 1.0f;
    }
    if (g_cdUsesMixer) {
        mixerGetControlDetailsA((HMIXEROBJ) g_cdDevice, &g_cdDetails, 0);
        volume = (g_cdValue.dwValue >> 9) & 0x7f;
    } else {
        DWORD value;

        if (auxGetVolume(g_cdDevice, &value) == 0) {
            volume = (value >> 9) & 0x7f;
        } else {
            volume = 0;
        }
    }

    float result = 1.0f - volume * (1.0f / 127.0f);

    if (result > 1.0f) {
        return 1.0f;
    }
    if (result < 0.0f) {
        return 0.0f;
    }
    return result;
}

// FUNCTION: RCRACERS 0x0040d720
void CDVolume::Open()
{
    if (g_cdIsOpen) {
        return;
    }

    MIXERLINEA line;
    MIXERLINECONTROLSA controls;
    MIXERCONTROLA control;
    AUXCAPSA caps;

    for (int i = mixerGetNumDevs() - 1; i >= 0; i--) {
        if (mixerOpen((LPHMIXER) &g_cdDevice, i, (DWORD) m_window, 0, CALLBACK_WINDOW) == 0) {
            memset(&line, 0, sizeof(line));
            line.cbStruct = sizeof(line);
            line.dwComponentType = MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC;
            if (mixerGetLineInfoA((HMIXEROBJ) g_cdDevice, &line, MIXER_GETLINEINFOF_COMPONENTTYPE) == 0) {
                memset(&controls, 0, sizeof(controls));
                memset(&control, 0, sizeof(control));
                controls.cbStruct = sizeof(controls);
                controls.dwLineID = line.dwLineID;
                controls.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
                controls.cControls = 1;
                controls.cbmxctrl = sizeof(control);
                controls.pamxctrl = &control;
                if (mixerGetLineControlsA((HMIXEROBJ) g_cdDevice, &controls, MIXER_GETLINECONTROLSF_ONEBYTYPE)
                    == 0) {
                    memset(&g_cdDetails, 0, sizeof(g_cdDetails));
                    g_cdValue.dwValue = 0;
                    g_cdDetails.cbStruct = sizeof(g_cdDetails);
                    g_cdDetails.dwControlID = control.dwControlID;
                    g_cdDetails.cChannels = 1;
                    g_cdDetails.cbDetails = sizeof(g_cdValue);
                    g_cdDetails.paDetails = &g_cdValue;
                    if (mixerGetControlDetailsA((HMIXEROBJ) g_cdDevice, &g_cdDetails, 0) == 0) {
                        g_cdUsesMixer = 1;
                        goto opened;
                    }
                }
            }
            mixerClose((HMIXER) g_cdDevice);
            g_cdDevice = -1;
        }
    }

    if (g_cdDevice == -1) {
        for (int j = auxGetNumDevs() - 1; j >= 0; j--) {
            auxGetDevCapsA(j, &caps, sizeof(caps));
            if (caps.wTechnology == AUXCAPS_CDAUDIO && (caps.dwSupport & AUXCAPS_VOLUME)) {
                g_cdDevice = j;
                g_cdUsesMixer = 0;
                goto opened;
            }
        }
    }
    return;

opened:
    g_cdIsOpen = 1;
    g_cdOriginalVolume = g_cdVolume = Get();
}
