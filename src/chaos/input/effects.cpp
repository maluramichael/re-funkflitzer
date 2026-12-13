// Thin helpers around DirectInput's force feedback effects

#include "chaos/input/joystick.h"

#include <dinput.h>

// GLOBAL: RCRACERS 0x00463c40
extern const GUID g_customForceGuid = {
    0xe84cd1c6, 0x81fa, 0x11d0, {0x94, 0xab, 0x00, 0x80, 0xc7, 0x4c, 0x7e, 0x95}};

// FUNCTION: RCRACERS 0x00454340
long FfSetGain(IDirectInputEffect* p_effect, long p_gain)
{
    if (!p_effect) {
        return E_INVALIDARG;
    }

    DIEFFECT effect = {sizeof(effect)};
    effect.dwGain = p_gain;
    return p_effect->SetParameters(&effect, DIEP_GAIN);
}

// FUNCTION: RCRACERS 0x00454390
long FfSetDirected(IDirectInputEffect* p_effect, long p_magnitude, unsigned long p_direction)
{
    if (!p_effect) {
        return E_INVALIDARG;
    }

    DICONSTANTFORCE force = {p_magnitude};
    DWORD axes[2] = {DIJOFS_X, DIJOFS_Y};
    LONG direction[2] = {p_direction, 0};
    DIEFFECT effect = {sizeof(effect)};
    effect.dwFlags = DIEFF_POLAR | DIEFF_OBJECTOFFSETS;
    effect.cAxes = 2;
    effect.rgdwAxes = axes;
    effect.rglDirection = direction;
    effect.cbTypeSpecificParams = sizeof(force);
    effect.lpvTypeSpecificParams = &force;
    return p_effect->SetParameters(&effect, DIEP_DIRECTION | DIEP_TYPESPECIFICPARAMS);
}

// FUNCTION: RCRACERS 0x00454420
long FfCreateCustomForce(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, long p_magnitude,
                         long p_direction)
{
    if (!p_device || !p_effect) {
        return E_INVALIDARG;
    }

    *p_effect = 0;
    DICONSTANTFORCE force = {p_magnitude};
    DWORD axes[2] = {DIJOFS_X, DIJOFS_Y};
    LONG direction[2] = {p_direction, 0};
    DIEFFECT effect;
    effect.dwSize = sizeof(effect);
    effect.dwFlags = DIEFF_POLAR | DIEFF_OBJECTOFFSETS;
    effect.dwDuration = INFINITE;
    effect.dwSamplePeriod = 10000;
    effect.dwGain = DI_FFNOMINALMAX;
    effect.dwTriggerButton = DIEB_NOTRIGGER;
    effect.dwTriggerRepeatInterval = 0;
    effect.cAxes = 2;
    effect.rgdwAxes = axes;
    effect.rglDirection = direction;
    effect.lpEnvelope = 0;
    effect.cbTypeSpecificParams = sizeof(force);
    effect.lpvTypeSpecificParams = &force;

    IDirectInputEffect* created;
    HRESULT result = p_device->CreateEffect(g_customForceGuid, &effect, &created, NULL);

    if (SUCCEEDED(result)) {
        *p_effect = created;
        return 0;
    }

    return result;
}

// FUNCTION: RCRACERS 0x004544f0
long FfCreateDirected(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, const GUID& p_guid,
                      long p_duration, long p_gain, long p_direction, long p_button)
{
    if (!p_device || !p_effect) {
        return E_INVALIDARG;
    }

    DWORD axes[2];
    LONG direction[2];
    IDirectInputEffect* created;
    DIENVELOPE envelope;
    DIEFFECT effect;
    *p_effect = 0;
    created = 0;
    envelope.dwSize = sizeof(envelope);
    envelope.dwAttackLevel = DI_FFNOMINALMAX;
    envelope.dwAttackTime = 0;
    envelope.dwFadeLevel = DI_FFNOMINALMAX;
    envelope.dwFadeTime = 0;
    axes[0] = DIJOFS_X;
    axes[1] = DIJOFS_Y;
    direction[0] = p_direction;
    direction[1] = 0;
    effect.dwSize = sizeof(effect);
    effect.dwFlags = DIEFF_POLAR | DIEFF_OBJECTOFFSETS;
    effect.dwDuration = p_duration;
    effect.dwSamplePeriod = 1000;
    effect.dwGain = p_gain;
    effect.dwTriggerButton = p_button == DIEB_NOTRIGGER ? p_button : DIJOFS_BUTTON(p_button);
    effect.dwTriggerRepeatInterval = 0;
    effect.cAxes = 2;
    effect.rgdwAxes = axes;
    effect.rglDirection = direction;
    effect.lpEnvelope = &envelope;
    effect.cbTypeSpecificParams = 0;
    effect.lpvTypeSpecificParams = 0;

    HRESULT result = p_device->CreateEffect(p_guid, &effect, &created, NULL);

    if (SUCCEEDED(result)) {
        *p_effect = created;
        return 0;
    }

    return result;
}

// FUNCTION: RCRACERS 0x004545f0
long FfCreateSpring(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, long p_duration,
                    long p_coefficientX, long p_offsetX, long p_coefficientY, long p_offsetY, long p_button)
{
    if (!p_device || !p_effect) {
        return E_INVALIDARG;
    }

    *p_effect = 0;
    return FfCreateCondition(p_device, p_effect, 0xb, p_duration, p_coefficientX, p_offsetX, p_coefficientY,
                             p_offsetY, p_button);
}

// FUNCTION: RCRACERS 0x00454630
long FfCreateDamper(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, long p_duration,
                    long p_coefficientX, long p_offsetX, long p_coefficientY, long p_offsetY, long p_button)
{
    if (!p_device || !p_effect) {
        return E_INVALIDARG;
    }

    *p_effect = 0;
    return FfCreateCondition(p_device, p_effect, 0xd, p_duration, p_coefficientX, p_offsetX, p_coefficientY,
                             p_offsetY, p_button);
}

// FUNCTION: RCRACERS 0x00454670
long FfCreateCondition(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, int p_type, long p_duration,
                       long p_coefficientX, long p_offsetX, long p_coefficientY, long p_offsetY, long p_button)
{
    if (!p_device || !p_effect) {
        return E_INVALIDARG;
    }

    *p_effect = 0;

    GUID guid;

    switch (p_type) {
    case 0xb:
        guid = GUID_Spring;
        break;
    case 0xc:
        guid = GUID_Inertia;
        break;
    case 0xd:
        guid = GUID_Damper;
        break;
    case 0xe:
        guid = GUID_Friction;
        break;
    }

    DICONDITION conditions[2];
    conditions[0].lOffset = p_offsetX;
    conditions[0].lPositiveCoefficient = p_coefficientX;
    conditions[0].lNegativeCoefficient = p_coefficientX;
    conditions[0].dwPositiveSaturation = DI_FFNOMINALMAX;
    conditions[0].dwNegativeSaturation = DI_FFNOMINALMAX;
    conditions[0].lDeadBand = 0;
    conditions[1].lOffset = p_offsetY;
    conditions[1].lPositiveCoefficient = p_coefficientY;
    conditions[1].lNegativeCoefficient = p_coefficientY;
    conditions[1].dwPositiveSaturation = DI_FFNOMINALMAX;
    conditions[1].dwNegativeSaturation = DI_FFNOMINALMAX;
    conditions[1].lDeadBand = 0;

    DWORD axes[2];
    int count = 0;

    if (p_coefficientX) {
        axes[count++] = DIJOFS_X;
    }

    if (p_coefficientY) {
        axes[count++] = DIJOFS_Y;
    }

    if (!p_coefficientX && !p_coefficientY) {
        count = 2;
        axes[0] = DIJOFS_X;
        axes[1] = DIJOFS_Y;
    }

    DWORD size;
    DICONDITION* params;

    if (count == 1) {
        size = sizeof(DICONDITION);
        params = p_coefficientX ? &conditions[0] : &conditions[1];
    } else {
        size = sizeof(conditions);
        params = conditions;
    }

    LONG direction[2] = {0, 0};

    DIEFFECT effect;
    effect.dwSize = sizeof(effect);
    effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    effect.dwDuration = p_duration;
    effect.dwSamplePeriod = 10000;
    effect.dwGain = DI_FFNOMINALMAX;
    effect.dwTriggerButton = p_button == DIEB_NOTRIGGER ? p_button : DIJOFS_BUTTON(p_button);
    effect.dwTriggerRepeatInterval = 0;
    effect.cAxes = count;
    effect.rgdwAxes = axes;
    effect.rglDirection = direction;
    effect.lpEnvelope = 0;
    effect.cbTypeSpecificParams = size;
    effect.lpvTypeSpecificParams = params;
    return p_device->CreateEffect(guid, &effect, p_effect, NULL);
}

// FUNCTION: RCRACERS 0x004548a0
long FfCreateConstant(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, long p_duration,
                      long p_direction, long p_magnitude, long p_attackTime, long p_attackLevel, long p_fadeTime,
                      long p_fadeLevel, long p_button)
{
    if (!p_device || !p_effect) {
        return E_INVALIDARG;
    }

    DWORD axes[2];
    LONG direction[2];
    DICONSTANTFORCE force;
    DIENVELOPE envelope;
    DIEFFECT effect;
    *p_effect = 0;
    envelope.dwSize = sizeof(envelope);
    axes[0] = DIJOFS_X;
    axes[1] = DIJOFS_Y;
    force.lMagnitude = p_magnitude;
    direction[1] = 0;
    envelope.dwAttackTime = p_attackTime;
    envelope.dwAttackLevel = p_attackLevel;
    envelope.dwFadeTime = p_fadeTime;
    envelope.dwFadeLevel = p_fadeLevel;
    effect.dwSize = sizeof(effect);
    direction[0] = p_direction;
    effect.dwFlags = DIEFF_POLAR | DIEFF_OBJECTOFFSETS;
    effect.dwDuration = p_duration;
    effect.dwSamplePeriod = 10000;
    effect.dwGain = DI_FFNOMINALMAX;
    effect.dwTriggerButton = p_button == DIEB_NOTRIGGER ? p_button : DIJOFS_BUTTON(p_button);
    effect.rgdwAxes = axes;
    effect.rglDirection = direction;
    effect.dwTriggerRepeatInterval = 0;
    effect.cAxes = 2;
    effect.lpEnvelope = &envelope;
    effect.cbTypeSpecificParams = sizeof(force);
    effect.lpvTypeSpecificParams = &force;
    return p_device->CreateEffect(GUID_ConstantForce, &effect, p_effect, NULL);
}

