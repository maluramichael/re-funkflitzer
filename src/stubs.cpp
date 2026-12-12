// Placeholders for functions that matched code calls but that are not rebuilt yet.
// They only give reccmp a name for the call target.
#include "chaos/graph/polygon.h"
#include "chaos/common.h"
#include "chaos/graph/surface.h"
#include "chaos/graph/texture.h"
#include "chaos/input/gameinput.h"
#include "chaos/input/joystick.h"
#include "chaos/io/inifile.h"
#include "chaos/io/resblock.h"
#include "lzo.h"

// defined here so that its initializer does not come before the matched ones
// GLOBAL: RCRACERS 0x010f4288
Surface g_screen;

// STUB: RCRACERS 0x0044d660
int __stdcall OnJoystickFound(int p_index, const JoystickCaps* p_caps, void* p_context)
{
    return 0;
}

// GLOBAL: RCRACERS 0x010dbefc
HWND g_window;

// STUB: RCRACERS 0x00460f80
int lzo1x_decompress(const unsigned char* p_src, unsigned int p_srcLength, unsigned char* p_dst,
                     unsigned int* p_dstLength, void* p_work)
{
    return 0;
}

// STUB: RCRACERS 0x004616d0
int lzo_init()
{
    return 0;
}

// STUB: RCRACERS 0x0040a040
int __fastcall LoadProfileInt(const char* p_section, const char* p_key, int p_default, const char* p_path)
{
    return 0;
}

// STUB: RCRACERS 0x0040a170
bool __fastcall SaveProfileInt(const char* p_section, const char* p_key, int p_value, const char* p_path)
{
    return 0;
}

// STUB: RCRACERS 0x0040a1b0
bool __fastcall SaveProfileString(const char* p_section, const char* p_key, const char* p_value, const char* p_path)
{
    return 0;
}

// STUB: RCRACERS 0x00454040
int __cdecl FixedDiv(int p_a, int p_b)
{
    return 0;
}

// STUB: RCRACERS 0x00454340
long FfSetGain(IDirectInputEffect* p_effect, long p_magnitude)
{
    return 0;
}

// STUB: RCRACERS 0x00454390
long FfSetDirected(IDirectInputEffect* p_effect, long p_magnitude, unsigned long p_direction)
{
    return 0;
}

// STUB: RCRACERS 0x00454420
long FfCreateCustomForce(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, int p_a, int p_b)
{
    return 0;
}

// STUB: RCRACERS 0x004544f0
long FfCreateDirected(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, const GUID& p_guid, int p_a,
                      int p_b, int p_c, int p_d)
{
    return 0;
}

// STUB: RCRACERS 0x004545f0
long FfCreateSpring(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, int p_a, int p_b, int p_c,
                    int p_d, int p_e, int p_f)
{
    return 0;
}

// STUB: RCRACERS 0x00454630
long FfCreateDamper(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, int p_a, int p_b, int p_c,
                    int p_d, int p_e, int p_f)
{
    return 0;
}

// STUB: RCRACERS 0x004548a0
long FfCreateConstant(IDirectInputDevice2A* p_device, IDirectInputEffect** p_effect, int p_a, int p_b, int p_c,
                      int p_d, int p_e, int p_f, int p_g, int p_h)
{
    return 0;
}
