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
#include "sim/pickups.h"
#include "sim/race.h"
#include "sim/script.h"
#include "chaos/misc/random.h"
#include "sim/selection.h"
#include "sim/sprite.h"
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

// STUB: RCRACERS 0x00414df0
bool Messages::OnMessage(const Message& p_message)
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

// STUB: RCRACERS 0x0041aa40
void Unk0x010d2ea8::Unk0x0041aa40()
{
}

// STUB: RCRACERS 0x0041ab40
void Unk0x010d2ea8::Unk0x0041ab40()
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

// STUB: RCRACERS 0x00410230
bool Camera::ProjectPoint(const Vector3& p_position, LinePoint* p_result)
{
    return 0;
}

// STUB: RCRACERS 0x0041b490
Target* Unk0x010d4888::Unk0x0041b490()
{
    return 0;
}

// GLOBAL: RCRACERS 0x010d4888
Unk0x010d4888 g_unk0x010d4888;

// GLOBAL: RCRACERS 0x010d1be0
int g_unk0x010d1be0;

// GLOBAL: RCRACERS 0x010d48a0
Track g_track;

// GLOBAL: RCRACERS 0x010d7db0
Vehicles g_vehicles;

// GLOBAL: RCRACERS 0x010d9218
Players g_players;

// GLOBAL: RCRACERS 0x010d2978
Messages g_messages;

// GLOBAL: RCRACERS 0x010d1e78
VModelList g_models;

// GLOBAL: RCRACERS 0x010d2e38
Unk0x010d2e38 g_unk0x010d2e38;

// GLOBAL: RCRACERS 0x010d2ea8
Unk0x010d2ea8 g_unk0x010d2ea8;

// GLOBAL: RCRACERS 0x010d29e8
SpriteList g_sprites;

// GLOBAL: RCRACERS 0x0046ff10
Font g_font;

// GLOBAL: RCRACERS 0x0046ff20
Font g_smallFont;

// built by the original at the top of the race file
// GLOBAL: RCRACERS 0x010d1ba8
SimGroup g_simulation;

// GLOBAL: RCRACERS 0x010f4ec8
FrameClock g_raceClock;

// GLOBAL: RCRACERS 0x010d4878
Unk0x010d4878 g_unk0x010d4878;

// GLOBAL: RCRACERS 0x010f4e90
Random g_random;

// STUB: RCRACERS 0x004018f0
void Unk0x004018f0(const char* p_title)
{
}

// STUB: RCRACERS 0x0040c070
ScriptFunction GetScriptFunction(int p_index)
{
    return 0;
}

// STUB: RCRACERS 0x0040cc80
int StartSound(int p_sound, const void* p_params)
{
    return 0;
}

// STUB: RCRACERS 0x0040cca0
int StartSoundAt(int p_sound, const Vector3& p_position, const void* p_params)
{
    return 0;
}

// STUB: RCRACERS 0x00417e00
int Script::Evaluate(int p_offset)
{
    return 0;
}

// STUB: RCRACERS 0x00417ed0
bool Script::OnMessage(const Message& p_message)
{
    return 0;
}

// STUB: RCRACERS 0x00418a00
void Unk0x010d2e38Entry::Unk0x00418a00()
{
}

// STUB: RCRACERS 0x004182c0
int Unk0x010d2e38Entry::Unk0x004182c0(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x004183d0
void Unk0x010d2e38Entry::Unk0x004183d0(int p_id, int p_value)
{
}

// STUB: RCRACERS 0x00418be0
void Unk0x010d2e38::Unk0x00418be0()
{
}

// STUB: RCRACERS 0x00418c20
void Unk0x010d2e38::Unk0x00418c20()
{
}

// STUB: RCRACERS 0x0041ab80
void Unk0x010d2ea8::Unk0x0041ab80(int p_vehicle, int p_type)
{
}

// STUB: RCRACERS 0x0041abe0
void Unk0x010d2ea8::Unk0x0041abe0()
{
}

// STUB: RCRACERS 0x0041adf0
int Unk0x010d4878Entry::Unk0x0041adf0(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x0041ae60
void Unk0x010d4878Entry::Unk0x0041ae60(int p_id, int p_value)
{
}

// STUB: RCRACERS 0x0041af20
void Unk0x010d4878Entry::Unk0x0041af20(int p_value)
{
}

// STUB: RCRACERS 0x0041b050
void Unk0x010d4878Entry::Unk0x0041b050(int p_value)
{
}

// STUB: RCRACERS 0x0041b1a0
void Unk0x010d4878Entry::Unk0x0041b1a0()
{
}

// STUB: RCRACERS 0x0041b200
void Unk0x010d4878::Unk0x0041b200()
{
}

// STUB: RCRACERS 0x0041b2f0
int Unk0x010d4888Entry::Unk0x0041b2f0(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x0041b330
void Unk0x010d4888Entry::Unk0x0041b330(int p_id, int p_value)
{
}

// STUB: RCRACERS 0x0041b340
void Unk0x010d4888Entry::Unk0x0041b340()
{
}

// STUB: RCRACERS 0x0041b380
void Unk0x010d4888Entry::Unk0x0041b380()
{
}

// STUB: RCRACERS 0x0041b3b0
void Unk0x010d4888Entry::Unk0x0041b3b0()
{
}

// STUB: RCRACERS 0x0041b640
void Track::SetValue(int p_id, int p_value)
{
}

// STUB: RCRACERS 0x0041db50
int Unk0x010d6258::Unk0x0041db50()
{
    return 0;
}

// STUB: RCRACERS 0x0041db70
void Unk0x010d6258::Unk0x0041db70(int p_value)
{
}

// STUB: RCRACERS 0x0041dd70
int Target::Unk0x0041dd70(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x0041de40
void Target::Unk0x0041de40(int p_id, int p_value)
{
}

// STUB: RCRACERS 0x004210b0
void Vehicles::Unk0x004210b0()
{
}

// STUB: RCRACERS 0x00423120
void Target::Unk0x00423120(const Vector3* p_position)
{
}

// STUB: RCRACERS 0x00440e50
int Track::GetValue(int p_id)
{
    return 0;
}
