// Placeholders for functions that matched code calls but that are not rebuilt yet.
// They only give reccmp a name for the call target.
#include "chaos/graph/polygon.h"
#include "chaos/common.h"
#include "chaos/graph/surface.h"
#include "chaos/input/gameinput.h"
#include "chaos/io/inifile.h"
#include "chaos/io/resblock.h"
#include "lzo.h"

// defined here so that its initializer does not come before the matched ones
// GLOBAL: RCRACERS 0x010f4288
Surface g_screen;

// STUB: RCRACERS 0x0044d660
BOOL __stdcall OnJoystickFound(const void* p_device, void* p_context)
{
    return 0;
}

// GLOBAL: RCRACERS 0x010dbefc
HWND g_window;

// STUB: RCRACERS 0x00452f00
void JoyOpen(HWND p_window)
{
}

// STUB: RCRACERS 0x00452f20
void JoyClose()
{
}

// STUB: RCRACERS 0x00452f40
unsigned int JoyEnum(JoystickCallback p_callback, JoystickInfo* p_joysticks)
{
    return 0;
}

// STUB: RCRACERS 0x00452f60
bool JoyGetState(int p_joystick, JoystickState* p_state)
{
    return 0;
}

// STUB: RCRACERS 0x00453e80
void JoySetForceA(int p_joystick, float p_value)
{
}

// STUB: RCRACERS 0x00453eb0
void JoySetForceVector(int p_joystick, float p_x, float p_y, float p_z)
{
}

// STUB: RCRACERS 0x00453ee0
void JoySetForceB(int p_joystick, float p_value)
{
}

// STUB: RCRACERS 0x00453f10
void JoySetForceC(int p_joystick, float p_value)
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

// STUB: RCRACERS 0x00450240
SimGroup::SimGroup()
{
}

// STUB: RCRACERS 0x00450340
bool SimGroup::OnMessage(const Message& p_message)
{
    return 0;
}

// STUB: RCRACERS 0x00450380
bool SimGroup::Unk0x04(int p_unused)
{
    return 0;
}

// STUB: RCRACERS 0x00450280
void SimGroup::Add(SimObject* p_object)
{
}

// STUB: RCRACERS 0x004502e0
void SimGroup::Remove(SimObject* p_object)
{
}

// STUB: RCRACERS 0x00451900
void Surface::DrawPlain(const Bitmap* p_bitmap, int p_x, int p_y)
{
}

// STUB: RCRACERS 0x00451cd0
void Surface::DrawMasked(const Bitmap* p_bitmap, const Bitmap* p_mask, int p_x, int p_y)
{
}

// STUB: RCRACERS 0x00452110
void Surface::DrawPlainPart(const Bitmap* p_bitmap, int p_x, int p_y, Size p_size)
{
}

// STUB: RCRACERS 0x00452280
void Surface::DrawTinted(const Bitmap* p_bitmap, int p_x, int p_y, int p_color, Size p_size)
{
}

// STUB: RCRACERS 0x00452470
void Surface::DrawRunsPart(const Bitmap* p_bitmap, int p_x, int p_y, Size p_size)
{
}

// STUB: RCRACERS 0x00452780
void Surface::DrawRunsTinted(const Bitmap* p_bitmap, int p_x, int p_y, int p_color, Size p_size)
{
}

// STUB: RCRACERS 0x00452cf0
bool Surface::ClipLine(LinePoint& p_from, LinePoint& p_to)
{
    return 0;
}

// STUB: RCRACERS 0x00450e40
bool IsClockwise(const LinePoint& p_a, const LinePoint& p_b, const LinePoint& p_c)
{
    return 0;
}

// STUB: RCRACERS 0x00451150
int NextEdge(Edge* p_edge, int p_index)
{
    return 0;
}

// STUB: RCRACERS 0x00451260
int StepEdge(Edge* p_edge)
{
    return 0;
}

// STUB: RCRACERS 0x00452b50
bool Surface::ClipLine(Point& p_from, Point& p_to)
{
    return 0;
}
