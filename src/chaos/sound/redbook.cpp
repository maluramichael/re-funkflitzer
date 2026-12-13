#include <string.h>
#include <windows.h>
#include <mmsystem.h>

#include "chaos/io/resource.h"
#include "chaos/sound/redbook.h"

extern HWND g_window;

// GLOBAL: RCRACERS 0x00469210
int g_cdDevice = -1;

// GLOBAL: RCRACERS 0x00471b40
MIXERCONTROLDETAILS g_cdDetails;

// GLOBAL: RCRACERS 0x00471b58
MIXERCONTROLDETAILS_UNSIGNED g_cdValue;

// the volume before the game touched it
// GLOBAL: RCRACERS 0x00471b84
float g_cdOriginalVolume;

// GLOBAL: RCRACERS 0x00471b88
float g_cdVolume;

// GLOBAL: RCRACERS 0x00471b8c
unsigned char g_cdIsOpen;

// GLOBAL: RCRACERS 0x00471b94
unsigned char g_cdUsesMixer;

// how many CD players are open, the last one restores the volume
// GLOBAL: RCRACERS 0x00471b90
int g_redbookCount;

// GLOBAL: RCRACERS 0x00471b60
Redbook g_redbook;

// the original calls an empty method that the linker folded with Resources::Release
inline void Redbook::ShowError(MCIERROR p_error)
{
    ((Resources*) this)->Release((void*) p_error);
}

// SYNTHETIC: RCRACERS 0x0040cf60
// $E2

// SYNTHETIC: RCRACERS 0x0040cf70
// $E1

// FUNCTION: RCRACERS 0x0040cf80
Redbook::Redbook()
{
    m_device = 0;
    m_isOpen = 0;
    m_window = 0;
    m_repeat = 0;
}

// FUNCTION: RCRACERS 0x0040cfa0
void Redbook::CheckEnd()
{
    MCI_STATUS_PARMS status;

    if (m_isOpen) {
        status.dwItem = MCI_STATUS_MODE;
        if (mciSendCommandA(m_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD) &status) == 0
            && status.dwReturn != MCI_MODE_PLAY) {
            switch (m_repeat) {
            case 1:
                PlayTrack(m_track);
                break;
            case 2:
                PlayAll();
                break;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0040d000
void Redbook::OnMessage(UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    switch (p_message) {
    case MM_MCINOTIFY:
        if (p_lParam == (LPARAM) m_device) {
            GetStatus();
            CheckEnd();
        }
        break;
    case MM_MIXM_LINE_CHANGE:
    case MM_MIXM_CONTROL_CHANGE:
        g_cdVolume = Get();
        break;
    }
}

// FUNCTION: RCRACERS 0x0040d050
bool Redbook::OpenDevice()
{
    if (!g_window || m_isOpen) {
        return false;
    }
    m_window = g_window;

    MCI_OPEN_PARMSA open;
    open.lpstrDeviceType = (LPCSTR) MCI_DEVTYPE_CD_AUDIO;
    MCIERROR error = mciSendCommandA(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID, (DWORD) &open);
    if (error) {
        ShowError(error);
        error = mciSendCommandA(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID | MCI_OPEN_SHAREABLE, (DWORD) &open);
        if (error) {
            ShowError(error);
            return false;
        }
    }

    m_isOpen = 1;
    m_device = open.wDeviceID;
    m_paused = 0;
    if (!g_cdIsOpen) {
        Open();
    }
    g_redbookCount++;

    MCI_SET_PARMS set;
    set.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
    error = mciSendCommandA(open.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD) &set);
    if (error) {
        ShowError(error);
        Close();
        return false;
    }
    return true;
}

// FUNCTION: RCRACERS 0x0040d130
void Redbook::Close()
{
    if (!m_isOpen) {
        return;
    }
    Stop();

    MCI_GENERIC_PARMS params;
    MCIERROR error = mciSendCommandA(m_device, MCI_CLOSE, 0, (DWORD) &params);
    if (error) {
        ShowError(error);
    }
    m_device = 0;
    m_isOpen = 0;
    g_redbookCount--;

    if (g_cdIsOpen && g_redbookCount <= 0) {
        SetVolume(g_cdOriginalVolume);
        g_cdIsOpen = 0;
        if (g_cdUsesMixer) {
            mixerClose((HMIXER) g_cdDevice);
        }
    }
}

// FUNCTION: RCRACERS 0x0040d1c0
int Redbook::GetStatus()
{
    if (!m_isOpen) {
        m_paused = 0;
        return 0;
    }

    MCI_STATUS_PARMS status;
    status.dwItem = MCI_STATUS_MODE;
    MCIERROR error = mciSendCommandA(m_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD) &status);
    if (error) {
        ShowError(error);
    } else {
        switch (status.dwReturn) {
        case MCI_MODE_PAUSE:
            m_paused = 1;
            return 4;
        case MCI_MODE_PLAY:
            m_paused = 0;
            return 2;
        case MCI_MODE_STOP:
            return m_paused ? 4 : 3;
        case MCI_MODE_OPEN:
            m_paused = 0;
            return 5;
        }
    }
    m_paused = 0;
    return 1;
}

// FUNCTION: RCRACERS 0x0040d280
unsigned int Redbook::GetTrackCount()
{
    MCI_STATUS_PARMS status;
    status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
    MCIERROR error = mciSendCommandA(m_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD) &status);
    if (error) {
        ShowError(error);
        return 0;
    }
    return status.dwReturn;
}

// FUNCTION: RCRACERS 0x0040d2d0
bool Redbook::PlayTrack(int p_track)
{
    MCI_STATUS_PARMS status;
    MCI_PLAY_PARMS play;

    m_track = p_track;
    m_paused = 0;

    status.dwTrack = p_track;
    status.dwItem = MCI_STATUS_POSITION;
    MCIERROR error = mciSendCommandA(m_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD) &status);
    if (error) {
        ShowError(error);
        return false;
    }
    play.dwFrom = status.dwReturn;

    status.dwItem = MCI_STATUS_LENGTH;
    error = mciSendCommandA(m_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD) &status);
    if (error) {
        ShowError(error);
        return false;
    }
    play.dwTo = play.dwFrom + status.dwReturn;
    play.dwCallback = MAKELONG(m_window, 0);

    error = mciSendCommandA(m_device, MCI_PLAY, MCI_NOTIFY | MCI_FROM | MCI_TO, (DWORD) &play);
    if (error) {
        ShowError(error);
        return false;
    }
    m_start = m_position = play.dwFrom;
    m_end = play.dwTo;
    return true;
}

// FUNCTION: RCRACERS 0x0040d3c0
bool Redbook::PlayAll()
{
    MCI_STATUS_PARMS status;
    MCI_PLAY_PARMS play;

    m_paused = 0;

    status.dwItem = MCI_STATUS_POSITION;
    status.dwTrack = 1;
    MCIERROR error = mciSendCommandA(m_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD) &status);
    if (error) {
        ShowError(error);
        return false;
    }
    play.dwFrom = status.dwReturn;

    unsigned int end = status.dwReturn;
    for (unsigned int i = 1; i < GetTrackCount(); i++) {
        status.dwItem = MCI_STATUS_LENGTH;
        status.dwTrack = i;
        error = mciSendCommandA(m_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK | MCI_WAIT, (DWORD) &status);
        if (error) {
            ShowError(error);
            return false;
        }
        end += status.dwReturn;
    }
    play.dwTo = end;
    play.dwCallback = MAKELONG(m_window, 0);

    error = mciSendCommandA(m_device, MCI_PLAY, MCI_NOTIFY | MCI_FROM | MCI_TO, (DWORD) &play);
    if (error) {
        ShowError(error);
        return false;
    }
    m_end = end;
    m_start = m_position = play.dwFrom;
    return true;
}

// FUNCTION: RCRACERS 0x0040d4b0
void Redbook::Stop()
{
    MCI_GENERIC_PARMS params;
    MCIERROR error = mciSendCommandA(m_device, MCI_STOP, 0, (DWORD) &params);

    if (error) {
        ShowError(error);
    }
    m_paused = 0;
}

// FUNCTION: RCRACERS 0x0040d4e0
void Redbook::Pause()
{
    if (GetStatus() != 2) {
        return;
    }

    MCI_STATUS_PARMS status;
    status.dwItem = MCI_STATUS_POSITION;
    MCIERROR error = mciSendCommandA(m_device, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD) &status);
    if (error) {
        ShowError(error);
        return;
    }

    MCI_GENERIC_PARMS params;
    error = mciSendCommandA(m_device, MCI_PAUSE, 0, (DWORD) &params);
    if (error) {
        ShowError(error);
        return;
    }
    m_paused = 1;
    m_position = status.dwReturn;
}

// FUNCTION: RCRACERS 0x0040d560
void Redbook::Resume()
{
    if (GetStatus() == 4) {
        MCI_PLAY_PARMS play;
        play.dwFrom = m_position;
        play.dwTo = m_end;
        play.dwCallback = MAKELONG(m_window, 0);

        MCIERROR error = mciSendCommandA(m_device, MCI_PLAY, MCI_NOTIFY | MCI_FROM | MCI_TO, (DWORD) &play);
        if (error) {
            ShowError(error);
        }
        m_paused = 0;
    }
}

// FUNCTION: RCRACERS 0x0040d5c0
void Redbook::ApplyVolume(float p_volume)
{
    if (g_cdIsOpen && p_volume >= 0.0f && p_volume <= 1.0f) {
        unsigned int level = (unsigned int) ((1.0f - p_volume) * 65532.0f);

        if (g_cdUsesMixer) {
            g_cdValue.dwValue = level;
            mixerSetControlDetails((HMIXEROBJ) g_cdDevice, &g_cdDetails, 0);
        } else {
            auxSetVolume(g_cdDevice, level << 16 | level);
        }
    }
}

// FUNCTION: RCRACERS 0x0040d640
void Redbook::SetVolume(float p_volume)
{
    ApplyVolume(p_volume);
    g_cdVolume = p_volume;
}

// FUNCTION: RCRACERS 0x0040d660
float Redbook::Get()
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
void Redbook::Open()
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
                        g_cdIsOpen = 1;
                        g_cdVolume = g_cdOriginalVolume = Get();
                        return;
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
                g_cdIsOpen = 1;
                g_cdVolume = g_cdOriginalVolume = Get();
                return;
            }
        }
    }
}
