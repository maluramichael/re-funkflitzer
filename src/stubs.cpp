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
#include "chaos/io/bfile.h"
#include "chaos/misc/memory.h"
#include "chaos/graph/bmtable.h"
#include "chaos/gui/button.h"
#include "util/string.h"
#include "lzo.h"

// GLOBAL: RCRACERS 0x010dd0b4
int g_lastError;

// GLOBAL: RCRACERS 0x010dbec8
WinBuffer* g_winBuffer;

// STUB: RCRACERS 0x0044bd80
void Surface::Unlock()
{
}

// STUB: RCRACERS 0x0044bdb0
void Surface::Flip()
{
}

// STUB: RCRACERS 0x00439960
TBPalette::TBPalette(int p_unk0x04, int p_unk0x08)
{
}

// STUB: RCRACERS 0x004399b0
TBPalette::TBPalette(const tagPALETTEENTRY* p_entries, int p_first, int p_count)
{
}

// STUB: RCRACERS 0x00439bc0
void TBPalette::Update()
{
}

// STUB: RCRACERS 0x0043ee80
void TBBitmapTable::ApplyColorMap(TableImage* p_image, unsigned char* p_map)
{
}

// hand written assembly in the original, not rebuilt
// STUB: RCRACERS 0x0044b5b0
void __cdecl FlipRows(void* p_data, unsigned int p_width, unsigned int p_height, int p_pitch)
{
}

// STUB: RCRACERS 0x0043b400
TBFile::TBFile()
{
}

// STUB: RCRACERS 0x0043b420
bool TBFile::FindChunk(const char* p_tag, int p_index)
{
    return 0;
}

// STUB: RCRACERS 0x0043b450
TBFile::~TBFile()
{
}

// STUB: RCRACERS 0x0043b650
bool TBFile::Open(const char* p_path, const char* p_mode)
{
    return 0;
}

// STUB: RCRACERS 0x0043ba00
void TBFile::Close()
{
}

// STUB: RCRACERS 0x0043ba40
unsigned int TBFile::Read(void* p_buffer, unsigned int p_length)
{
    return 0;
}

// STUB: RCRACERS 0x0043bae0
int TBFile::Seek(int p_offset, int p_origin)
{
    return 0;
}

// STUB: RCRACERS 0x0043bb70
int TBFile::ReadString(char* p_buffer, int p_size)
{
    return 0;
}

// STUB: RCRACERS 0x0043c5e0
int StringLength(const char* p_text)
{
    return 0;
}

// STUB: RCRACERS 0x0043c6a0
int CompareNoCase(const char* p_a, const char* p_b)
{
    return 0;
}

// STUB: RCRACERS 0x0043d2b0
TBIButton::TBIButton(TBIPage* p_page, int p_type, TBFile* p_file)
{
}

// STUB: RCRACERS 0x0043f5e0
TBBFile::TBBFile()
{
}

// STUB: RCRACERS 0x0043f610
TBBFile::~TBBFile()
{
}

// STUB: RCRACERS 0x0043f780
bool TBBFile::FindChunk(const char* p_tag, int p_index)
{
    return 0;
}

// STUB: RCRACERS 0x00440990
void* __fastcall AllocMemory(unsigned int p_size, unsigned int p_flags)
{
    return 0;
}

// STUB: RCRACERS 0x004409b0
void __fastcall FreeMemory(void* p_data)
{
}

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
