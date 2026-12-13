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
#include "chaos/misc/frameclock.h"
#include "chaos/graph/font.h"
#include "sim/messages.h"
#include "sim/race.h"
#include "sim/track.h"
#include "sim/vmodel.h"
#include "util/string.h"
#include "lzo.h"

// GLOBAL: RCRACERS 0x010dd0b4
int g_lastError;

// GLOBAL: RCRACERS 0x010dbec8
WinBuffer* g_winBuffer;

// STUB: RCRACERS 0x00436a60
void WinBuffer::Show(int p_x, int p_y, int p_width, int p_height, unsigned char p_stretch)
{
}

// STUB: RCRACERS 0x0043f590
void UpdateList::Clear()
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

// hand written assembly in the original (64 bit shifts around idiv), not rebuilt
// STUB: RCRACERS 0x00454040
int __cdecl FixedDiv(int p_a, int p_b)
{
    return 0;
}

// STUB: RCRACERS 0x0041b9d0
void Track::Open()
{
}

// STUB: RCRACERS 0x0041b710
void Track::Close()
{
}

// STUB: RCRACERS 0x00423010
bool Vehicles::AllStopped()
{
    return 0;
}

// STUB: RCRACERS 0x00423040
bool Vehicles::IsOver()
{
    return 0;
}

// STUB: RCRACERS 0x004287c0
int Players::GetLaps()
{
    return 0;
}

// STUB: RCRACERS 0x0040c8a0
void CloseNetworkRace()
{
}

// STUB: RCRACERS 0x0040c940
void CloseLocalRace()
{
}

// STUB: RCRACERS 0x004018b0
void ShowMenu()
{
}

// STUB: RCRACERS 0x0040ca00
bool StartMusic(int p_unused)
{
    return 0;
}

// STUB: RCRACERS 0x0041b9f0
void Track::Reload()
{
}

// STUB: RCRACERS 0x0041c7d0
bool Track::OnMessage(const Message& p_message)
{
    return 0;
}

// STUB: RCRACERS 0x0041b8d0
void* Track::LoadFile(int p_number, const char* p_name, int p_flags)
{
    return 0;
}

// STUB: RCRACERS 0x00410330
bool Camera::Project(const Vector3& p_position, Projection* p_result, float p_radius)
{
    return 0;
}

// STUB: RCRACERS 0x00415070
void ModelData::DrawPart(int p_part, const ModelTransform* p_transform, const PartTransform* p_partTransform)
{
}

// STUB: RCRACERS 0x004156b0
void DoNothing(ModelData* p_model)
{
}

// STUB: RCRACERS 0x00414df0
bool Messages::OnMessage(const Message& p_message)
{
    return 0;
}

// STUB: RCRACERS 0x00414e30
bool Messages::OnDraw(const Message* p_message)
{
    return 0;
}

// STUB: RCRACERS 0x0041b450
void FrameClock::EndFrame()
{
}

// STUB: RCRACERS 0x004218f0
void Vehicles::SetView(unsigned int p_view)
{
}

// STUB: RCRACERS 0x00421ac0
void Vehicles::Unk0x00421ac0()
{
}

// STUB: RCRACERS 0x00421c60
void Vehicles::Unk0x00421c60()
{
}

// STUB: RCRACERS 0x00421df0
void Vehicles::Unk0x00421df0()
{
}

// STUB: RCRACERS 0x00422530
void Vehicles::Unk0x00422530()
{
}

// STUB: RCRACERS 0x00418c50
void Unk0x010d2e38::Unk0x00418c50()
{
}

// STUB: RCRACERS 0x00418c80
void Unk0x010d2e38::Unk0x00418c80()
{
}

// STUB: RCRACERS 0x0041ac20
void Unk0x010d2ea8::Unk0x0041ac20()
{
}

// STUB: RCRACERS 0x0041ac50
void Unk0x010d2ea8::Unk0x0041ac50()
{
}

// STUB: RCRACERS 0x00415c90
void Unk0x010d29e8::Unk0x00415c90()
{
}

// STUB: RCRACERS 0x00415cb0
void Unk0x010d29e8::Unk0x00415cb0()
{
}

// STUB: RCRACERS 0x00415ce0
void Unk0x010d29e8::Unk0x00415ce0()
{
}

// STUB: RCRACERS 0x004163d0
void Unk0x010d2b10::Unk0x004163d0()
{
}

// STUB: RCRACERS 0x00412f20
bool SelectView(unsigned int p_view)
{
    return 0;
}

// STUB: RCRACERS 0x00413090
void Unk0x00413090()
{
}

// STUB: RCRACERS 0x00413590
void Unk0x00413590()
{
}

// GLOBAL: RCRACERS 0x010d48a0
Track g_track;

// GLOBAL: RCRACERS 0x010d7db0
Vehicles g_vehicles;

// GLOBAL: RCRACERS 0x010d9218
Players g_players;

// GLOBAL: RCRACERS 0x010d2e08
char g_unk0x010d2e08;

// GLOBAL: RCRACERS 0x010d2978
Messages g_messages;

// GLOBAL: RCRACERS 0x010d1e78
VModelList g_models;

// GLOBAL: RCRACERS 0x010d2e38
Unk0x010d2e38 g_unk0x010d2e38;

// GLOBAL: RCRACERS 0x010d2ea8
Unk0x010d2ea8 g_unk0x010d2ea8;

// GLOBAL: RCRACERS 0x010d29e8
Unk0x010d29e8 g_unk0x010d29e8;

// GLOBAL: RCRACERS 0x010d2b10
Unk0x010d2b10 g_unk0x010d2b10;

// GLOBAL: RCRACERS 0x010d2bc8
unsigned int g_viewCount;

// GLOBAL: RCRACERS 0x0046ff10
Font g_font;

// built by the original at the top of the race file
// GLOBAL: RCRACERS 0x010d1ba8
SimGroup g_simulation;

// GLOBAL: RCRACERS 0x010f4ec8
FrameClock g_raceClock;
