// Placeholders for functions that matched code calls but that are not rebuilt yet.
// They only give reccmp a name for the call target.
#include "chaos/common.h"
#include "chaos/graph/surface.h"
#include "chaos/input/gameinput.h"
#include "chaos/io/resblock.h"
#include "lzo.h"

// STUB: RCRACERS 0x0044e020
File::File()
{
}

// STUB: RCRACERS 0x0044e030
File::~File()
{
}

// STUB: RCRACERS 0x0044e040
bool File::Open(const char* p_path, int p_mode)
{
    return 0;
}

// STUB: RCRACERS 0x0044e0d0
void File::Close()
{
}

// defined here so that its initializer does not come before the matched ones
// GLOBAL: RCRACERS 0x010f4288
LineTable g_screen;

// STUB: RCRACERS 0x0044cfc0
GameInput::GameInput()
{
}

// STUB: RCRACERS 0x0044d030
GameInput::~GameInput()
{
}

// STUB: RCRACERS 0x0044d970
bool GameInput::IsKeyDown(unsigned int p_key)
{
    return 0;
}

// STUB: RCRACERS 0x0044db50
bool GameInput::IsButtonDown(unsigned int p_device, unsigned int p_button)
{
    return 0;
}

// STUB: RCRACERS 0x0044db90
float GameInput::GetAxis(unsigned int p_device, unsigned int p_axis)
{
    return 0;
}

// STUB: RCRACERS 0x0044dbc0
unsigned char GameInput::GetHat(unsigned int p_device)
{
    return 0;
}

// STUB: RCRACERS 0x0044de70
char* __cdecl Format(const char* p_format, ...)
{
    return 0;
}

// STUB: RCRACERS 0x0044de90
void Assert(const char* p_file, int p_line, const char* p_message, int p_fatal)
{
}

// STUB: RCRACERS 0x00451300
ResBlock::ResBlock()
{
}

// STUB: RCRACERS 0x00451320
ResBlock::~ResBlock()
{
}

// STUB: RCRACERS 0x00451410
bool ResBlock::Open(const char* p_name, const char** p_paths)
{
    return 0;
}

// STUB: RCRACERS 0x004514f0
void ResBlock::Close()
{
}

// STUB: RCRACERS 0x00451730
bool ResBlock::OpenFile(const char* p_name, File* p_file)
{
    return 0;
}

// STUB: RCRACERS 0x004517b0
void* ReadWholeFile(File* p_file, void* p_buffer, unsigned int p_capacity)
{
    return 0;
}

// STUB: RCRACERS 0x00451530
int ResBlock::FindIndex(const char* p_name)
{
    return 0;
}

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
