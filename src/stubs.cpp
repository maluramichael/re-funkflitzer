// Placeholders for functions that matched code calls but that are not rebuilt yet.
// They only give reccmp a name for the call target.
#define PICKUPS_ADD // see sim/pickups.h
#include "chaos/graph/polygon.h"
#include "chaos/common.h"
#include "chaos/graph/surface.h"
#include "chaos/graph/texture.h"
#include "chaos/input/controlmap.h"
#include "chaos/input/gameinput.h"
#include "chaos/input/joystick.h"
#include "chaos/io/inifile.h"
#include "chaos/io/resblock.h"
#include "chaos/io/bfile.h"
#include "chaos/misc/memory.h"
#include "chaos/graph/bmtable.h"
#include "chaos/gui/button.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/gui/editbutton.h"
#include "chaos/gui/textlayout.h"
#include "chaos/misc/frameclock.h"
#include "chaos/graph/font.h"
#include "sim/messages.h"
#include "menus/tracklist.h"
#include "menus/screens.h"
#include "menus/vdraw.h"
#include "sim/players.h"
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
#include "sim/weapons.h"
#include "shell/app.h"
#include "shell/controls.h"
#include "shell/library.h"
#include "shell/menulib.h"
#include "shell/myeditbutton.h"
#include "shell/stringlistbox.h"
#include "shell/tooltip.h"
#include "chaos/sound/device.h"
#include "shell/windowlib.h"
#include "sim/musicplayer.h"
#include "sim/props.h"
#include "sim/sounddevice.h"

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
TBPalette::TBPalette(const char* p_file, int p_unk0x08)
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

// STUB: RCRACERS 0x0040ca00
bool StartMusic(int p_unused)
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

// GLOBAL: RCRACERS 0x010d6ee4
int g_surfaces[0x100];

// GLOBAL: RCRACERS 0x010d7348
float g_unk0x010d7348;

// GLOBAL: RCRACERS 0x010d734c
float g_frameTime;

// GLOBAL: RCRACERS 0x010d7350
float g_gravity;

// GLOBAL: RCRACERS 0x010d7364
float g_unk0x010d7364;

// GLOBAL: RCRACERS 0x010d7368
float g_unk0x010d7368;

// parts of g_route that the vehicle physics reads
// GLOBAL: RCRACERS 0x010d72e4
Vector3 g_startPositions[4];

// GLOBAL: RCRACERS 0x010d7314
Vector3 g_startDirections[4];

// GLOBAL: RCRACERS 0x010d7354
int g_turnoverTime;

// GLOBAL: RCRACERS 0x010d7358
int g_recoverTime;

// GLOBAL: RCRACERS 0x010d736c
float g_computerSlowDown;

// GLOBAL: RCRACERS 0x010d7370
float g_easyComputerSlowDown;

// GLOBAL: RCRACERS 0x010d7374
float g_humanSpeedUp;

// GLOBAL: RCRACERS 0x010d7378
float g_easyHumanSpeedUp;

// GLOBAL: RCRACERS 0x010d7db0
Vehicles g_vehicles;

// GLOBAL: RCRACERS 0x010d2978
Messages g_messages;

// GLOBAL: RCRACERS 0x010d1e78
VModelList g_models;

// GLOBAL: RCRACERS 0x010d2ea8
WeaponList g_weapons;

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

// GLOBAL: RCRACERS 0x010d73a8
ControlMap g_controls[4];

// GLOBAL: RCRACERS 0x0046ff18
Font g_statusFont;

// GLOBAL: RCRACERS 0x0046ff28
Font g_nameFont;

// GLOBAL: RCRACERS 0x010d4878
TrackSoundList g_trackSounds;

// GLOBAL: RCRACERS 0x010f4e90
Random g_random;

// GLOBAL: RCRACERS 0x010f4e94
Random g_effectRandom;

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

// STUB: RCRACERS 0x00417ed0
bool Script::OnMessage(const Message& p_message)
{
    return 0;
}

// STUB: RCRACERS 0x00440e50
int Track::GetValue(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x0040fec0
void Trail::Start(void* p_bitmap, float p_size)
{
}

// STUB: RCRACERS 0x0040fee0
void Trail::Add(const Vector3* p_position, const Vector3* p_velocity, int p_count)
{
}

// STUB: RCRACERS 0x0040fd40
void Billboard::Set(BitmapSet* p_bitmaps, float p_size)
{
}

// STUB: RCRACERS 0x0040fd60
void Billboard::Draw(const Vector3& p_position, unsigned char p_keepDepth)
{
}

// STUB: RCRACERS 0x0040fe90
bool Billboard::Next()
{
    return 0;
}

// STUB: RCRACERS 0x0040ffb0
void Trail::Prepare()
{
}

// STUB: RCRACERS 0x00410100
void Trail::Draw()
{
}

// STUB: RCRACERS 0x004101d0
int GetTrackColor(int p_red, int p_green, int p_blue)
{
    return 0;
}

// STUB: RCRACERS 0x0040ca70
bool IsSoundIdle(int p_sound)
{
    return 0;
}

// STUB: RCRACERS 0x0040ca90
void StopSound(int p_sound)
{
}

// STUB: RCRACERS 0x0040cba0
bool UpdateSound(int p_sound, const SoundParams* p_params)
{
    return 0;
}

// STUB: RCRACERS 0x00412bc0
int GetLoudness(const Vector3& p_position)
{
    return 0;
}

// STUB: RCRACERS 0x00410450
void Camera::SetModel(const void* p_data)
{
}

// STUB: RCRACERS 0x0040cdc0
bool IsSoundStarted()
{
    return 0;
}

// STUB: RCRACERS 0x004133f0
void SetBackdropSize(int p_width, int p_height)
{
}

// STUB: RCRACERS 0x00412d60
void Unk0x00412d60()
{
}

// STUB: RCRACERS 0x004134e0
void DrawBackdropPart(int p_x, int p_y, int p_width, int p_height)
{
}

// STUB: RCRACERS 0x00430eb0
int GetTrackNumber(const char* p_name)
{
    return 0;
}

// STUB: RCRACERS 0x00409c60
void Unk0x0046ff80::Unk0x00409c60()
{
}

// GLOBAL: RCRACERS 0x0046ff80
Unk0x0046ff80 g_unk0x0046ff80;

// GLOBAL: RCRACERS 0x00468dc4
const char* g_dataPaths[9] = {"Data\\"};

// GLOBAL: RCRACERS 0x0046fe0c
char g_gamePath[260];

// GLOBAL: RCRACERS 0x0046fb10
HWND g_mainWindow;

// GLOBAL: RCRACERS 0x0046ff38
HCURSOR g_waitCursor;

// GLOBAL: RCRACERS 0x010da394
int g_unk0x010da394;

// GLOBAL: RCRACERS 0x010da398
int g_unk0x010da398;

// GLOBAL: RCRACERS 0x010da95c
int g_gammaOffset;

// GLOBAL: RCRACERS 0x010da960
int g_unk0x010da960;

// GLOBAL: RCRACERS 0x010dbf50
int g_unk0x010dbf50;

// GLOBAL: RCRACERS 0x010dbf64
int g_unk0x010dbf64;

// GLOBAL: RCRACERS 0x010f4c80
IniFile g_gameIni(0);

// GLOBAL: RCRACERS 0x010d1be0
Race g_race;

// declared where they are called
void StartEngineSound(int p_vehicle);
void StopEngineSound(int p_vehicle);
void UpdateEngineSounds();
void ScrollTo(const Point* p_position);
void RedrawBackdrop();

// STUB: RCRACERS 0x00413410
void ScrollTo(const Point* p_position)
{
}

// STUB: RCRACERS 0x00412b90
void RedrawBackdrop()
{
}

// behind g_controls, the loops over them end here; VC6 lays out .bss by a hash of the
// name, and this one lands there
// GLOBAL: RCRACERS 0x010d7da8
int g_signNo;

// GLOBAL: RCRACERS 0x0046a734
char* g_trackListTexts[4];

// GLOBAL: RCRACERS 0x010daca0
TrackList g_amateurTracks;

// GLOBAL: RCRACERS 0x010dac80
TrackList g_proTracks;

// GLOBAL: RCRACERS 0x010dad00
TrackList g_superTracks;

// GLOBAL: RCRACERS 0x010dad20
TrackList g_randomTracks;

// STUB: RCRACERS 0x0042e5e0
void Profile::Load(int p_unused)
{
}

// STUB: RCRACERS 0x0042e630
void Profile::Save(int p_unused)
{
}

// STUB: RCRACERS 0x00430f40
int TrackList::Find(const char* p_name)
{
    return 0;
}

// STUB: RCRACERS 0x00431240
bool TrackList::Select(ScriptInfo* p_tracks, int* p_count)
{
    return 0;
}

// STUB: RCRACERS 0x004312f0
void TrackList::Shuffle()
{
}

// STUB: RCRACERS 0x0042c320
int __fastcall OnHeatResults(int p_id, int p_value)
{
    return 1;
}

// STUB: RCRACERS 0x0042bcd0
void __fastcall SetupHeatResults()
{
}

// STUB: RCRACERS 0x0042cec0
int __fastcall OnQualifyingResults(int p_id, int p_value)
{
    return 2;
}

// STUB: RCRACERS 0x0042c8d0
void __fastcall SetupQualifyingResults()
{
}

// STUB: RCRACERS 0x004288b0
int __fastcall OnContinueDialog(int p_id, int p_value)
{
    return 3;
}

// STUB: RCRACERS 0x00428820
void __fastcall SetupContinueDialog()
{
}

// STUB: RCRACERS 0x00430ef0
const char* __fastcall GetCupName(int p_cup)
{
    return 0;
}

// STUB: RCRACERS 0x00429070
int __fastcall GetColorIndex(unsigned int p_rgb)
{
    return 0;
}

// STUB: RCRACERS 0x0042aeb0
void __fastcall OpenControlPrefs()
{
}

// STUB: RCRACERS 0x0042b1c0
void __fastcall TranslateText(char* p_text)
{
}

// STUB: RCRACERS 0x0042b490
int __fastcall ApplyResolution(int p_resolution)
{
    return 0;
}

// STUB: RCRACERS 0x0042bc80
void __fastcall ShowExitDialog(int p_unused)
{
}

// STUB: RCRACERS 0x0042d740
void __fastcall LoadCurrentSettings()
{
}

// STUB: RCRACERS 0x0042d750
void __fastcall SaveCurrentSettings()
{
}

// STUB: RCRACERS 0x0042d760
void __fastcall ResetCurrentSettings()
{
}

// STUB: RCRACERS 0x0042d770
void __fastcall ApplyCurrentSettings()
{
}

// STUB: RCRACERS 0x0042d7d0
int __fastcall OnChoice(TBIButton* p_button, int p_event, const int* p_choices, int* p_value)
{
    return 5;
}

// STUB: RCRACERS 0x0042d890
int __fastcall OnSlider(TBIButton* p_button, int p_event, int* p_value, int p_max)
{
    return 6;
}

// STUB: RCRACERS 0x0042dcb0
void __fastcall OpenRacePrefs()
{
}

// STUB: RCRACERS 0x0042dcd0
void __fastcall SetupSoundPrefs(TBInterface* p_page)
{
}

// STUB: RCRACERS 0x00430030
void __fastcall ShowTrackSelection()
{
}

// STUB: RCRACERS 0x004306c0
int __fastcall OnIntroButton(TBIButton* p_button, int p_event)
{
    return 7;
}

// the object behind the track selection
struct Unk0x010dac60 {
    void Unk0x00430300();
    void Unk0x00430350(int p_mode, int p_unk);

    int m_unk0x00;
};

// STUB: RCRACERS 0x00430300
void Unk0x010dac60::Unk0x00430300()
{
}

// GLOBAL: RCRACERS 0x010dac60
Unk0x010dac60 g_unk0x010dac60;

// GLOBAL: RCRACERS 0x010dad68
VehicleDisplay g_vehicleDisplay;

// STUB: RCRACERS 0x00431bc0
void VehicleDisplay::Open(const char* p_file)
{
}

// STUB: RCRACERS 0x00431c10
void VehicleDisplay::Close()
{
}

// STUB: RCRACERS 0x00431c20
void VehicleDisplay::Load(int p_slot, int p_car, int p_color, unsigned char p_computer)
{
}

// STUB: RCRACERS 0x00431d30
void VehicleDisplay::Begin()
{
}

// STUB: RCRACERS 0x00431df0
void VehicleDisplay::End()
{
}

// STUB: RCRACERS 0x00431e10
void VehicleDisplay::Draw(int p_slot, int p_x, int p_y)
{
}

// STUB: RCRACERS 0x00432f20
int __fastcall SetControlFlags(int p_flags, int p_id, int p_type)
{
    return 0;
}

// STUB: RCRACERS 0x00433510
void __fastcall SetHandlers(int p_id, DrawHandler p_draw, ChangeHandler p_change, MenuHandler p_click)
{
}

// STUB: RCRACERS 0x00433620
TBFont* __fastcall LoadFont(const char* p_name)
{
    return 0;
}

// STUB: RCRACERS 0x00433e50
int TBFont::GetWidth(const char* p_text, int p_length, unsigned char p_kerning)
{
    return 0;
}

// STUB: RCRACERS 0x00433ee0
int TBFont::GetHeight(const char* p_text, int p_length)
{
    return 0;
}

// STUB: RCRACERS 0x00433f50
void TBFont::DrawString(TBBuffer* p_buffer, const char* p_text, int p_x, int p_y, int p_length)
{
}

// STUB: RCRACERS 0x00434c90
TBBuffer* TBBuffer::Select()
{
    return 0;
}

// STUB: RCRACERS 0x00436820
int TBBuffer::SetColor(int p_color)
{
    return 0;
}

// STUB: RCRACERS 0x004368e0
unsigned int TBBuffer::SetMode(int p_mode)
{
    return 0;
}

// STUB: RCRACERS 0x00436960
unsigned int TBBuffer::ClearMode(int p_mode)
{
    return 0;
}

// STUB: RCRACERS 0x00439c20
int TBPaletteSearch::FindNearest(const tagPALETTEENTRY* p_color, int p_first, int p_count)
{
    return 0;
}

// STUB: RCRACERS 0x0043aaf0
int __fastcall Wait(int p_time, int p_iconified)
{
    return 0;
}

// STUB: RCRACERS 0x0043cd30
int TBFontTextControl::GetWidth(const char* p_text, int p_length)
{
    return 0;
}

// STUB: RCRACERS 0x0043ce00
int TBFontTextControl::GetHeight(const char* p_text, int p_length)
{
    return 0;
}

// STUB: RCRACERS 0x0043d060
TBTextControl::TBTextControl(const char* p_text, unsigned int p_flags)
{
}

// STUB: RCRACERS 0x0043d0a0
int TBTextControl::NextWord(const char* p_text, int* p_width, int* p_height)
{
    return 0;
}

// STUB: RCRACERS 0x0043d0f0
int TBTextControl::GetWidth(const char* p_text, int p_length)
{
    return 0;
}

// STUB: RCRACERS 0x0043d120
int TBTextControl::GetHeight(const char* p_text, int p_length)
{
    return 0;
}

// STUB: RCRACERS 0x0043d130
void TBTextControl::Draw()
{
}

// STUB: RCRACERS 0x0043daa0
int __fastcall SetButtonFrame(int p_id, int p_frame)
{
    return 0;
}

// the edit fields and what they call

// STUB: RCRACERS 0x0043d510
void TBIButton::Draw()
{
}

// STUB: RCRACERS 0x0043d600
unsigned int TBIButton::OnInput(unsigned int p_input)
{
    return 0;
}

// STUB: RCRACERS 0x0043d640
void TBIButton::OnRelease(int p_flags)
{
}

// STUB: RCRACERS 0x0043da00
void TBIButton::Move(int p_dx, int p_dy, unsigned char p_keepOrigin)
{
}

// STUB: RCRACERS 0x0043da40
void TBIButton::Resize(int p_dx, int p_dy, unsigned char p_keepOrigin)
{
}

// STUB: RCRACERS 0x0043da60
void TBIButton::Unk0x18()
{
}

// the next two are folded with other empty functions in the original
void TBIButton::Enable(unsigned char p_enable)
{
}

int TBIButton::GetPropertyPage(_PROPSHEETPAGEA* p_page)
{
    return 0;
}

// STUB: RCRACERS 0x0043d6a0
bool TBIButton::Save(TBFile* p_file)
{
    return false;
}

// STUB: RCRACERS 0x00437490
void DestroyControl(HWND p_window)
{
}

// STUB: RCRACERS 0x00439270
int SetPointer(int p_pointer, unsigned int p_priority)
{
    return 0;
}

// STUB: RCRACERS 0x00432f00
TBIButton* __fastcall FindButton(int p_id, int p_unk0x28)
{
    return 0;
}

// STUB: RCRACERS 0x0043a050
TBWinBuffer::TBWinBuffer(HWND p_window, int p_bitsPerPixel, int p_unk)
{
}

// STUB: RCRACERS 0x0043a5b0
TBWinBuffer* FindWinBuffer(HWND p_window)
{
    return 0;
}

// STUB: RCRACERS 0x004393e0
void HandleKeyMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
}

// STUB: RCRACERS 0x0043ba90
unsigned int TBFile::Write(const void* p_buffer, unsigned int p_length)
{
    return 0;
}

// GLOBAL: RCRACERS 0x010dae14
TBIButton* g_activeButton;

// GLOBAL: RCRACERS 0x010dbee0
HPALETTE g_palette;

// GLOBAL: RCRACERS 0x010dbee4
int g_unk0x010dbee4;

// GLOBAL: RCRACERS 0x010dbf4c
int g_unk0x010dbf4c;

// GLOBAL: RCRACERS 0x010dbf78
TBBuffer* g_unk0x010dbf78;

// GLOBAL: RCRACERS 0x010dbf88
int g_unk0x010dbf88;

// GLOBAL: RCRACERS 0x010dbf8c
int g_unk0x010dbf8c;

// GLOBAL: RCRACERS 0x010dca10
HINSTANCE g_instance;

// GLOBAL: RCRACERS 0x010dd31c
int g_fileVersion;

// GLOBAL: RCRACERS 0x010dee00
int g_unk0x010dee00;

// STUB: RCRACERS 0x0043c830
int __fastcall StringToInt(const char* p_text)
{
    return 0;
}

// the library and program parts that src/shell calls

// GLOBAL: RCRACERS 0x010dae08
TBHotspot* g_controlList;

// GLOBAL: RCRACERS 0x010dbedc
HBRUSH g_tooltipBrush;

// GLOBAL: RCRACERS 0x010dbef0
Dialog* g_dialog;

// GLOBAL: RCRACERS 0x010dbf20
int g_mouseX;

// GLOBAL: RCRACERS 0x010dbf24
int g_mouseY;

// GLOBAL: RCRACERS 0x010dbf54
int g_unk0x010dbf54;

// GLOBAL: RCRACERS 0x010dbf5c
TBBuffer* g_mouseBuffer;

// STUB: RCRACERS 0x00401000
void SetupAbout()
{
}

// STUB: RCRACERS 0x004095f0
Dialog::~Dialog()
{
}

// STUB: RCRACERS 0x00409660
void UpdateNetwork()
{
}

// STUB: RCRACERS 0x00409be0
int TrackScreen::Unk0x00409be0()
{
    return 0;
}

// STUB: RCRACERS 0x00409de0
void TrackScreen::Unk0x00409de0(TBPalette* p_palette)
{
}

// STUB: RCRACERS 0x0040cd70
void UpdateSound()
{
}

// STUB: RCRACERS 0x00412b80
void InitNetwork()
{
}

// STUB: RCRACERS 0x00412ee0
void ShutdownNetwork()
{
}

// STUB: RCRACERS 0x0042b560
void InitPalette()
{
}

// STUB: RCRACERS 0x0042bca0
void ExitWithoutStart()
{
}

// STUB: RCRACERS 0x00430000
void StartLoading()
{
}

// STUB: RCRACERS 0x00430820
unsigned char IsDemo()
{
    return 0;
}

// STUB: RCRACERS 0x00430fa0
void TrackList::Add(const char* p_name)
{
}

// STUB: RCRACERS 0x00431220
ScriptInfo* TrackList::Get(int p_index)
{
    return 0;
}

// STUB: RCRACERS 0x004312c0
bool TrackList::Has(int p_index)
{
    return 0;
}

// STUB: RCRACERS 0x004313b0
void InitProfiles()
{
}

// STUB: RCRACERS 0x00432c3d
int __cdecl GetCpuType(int p_unk)
{
    return 0;
}

// STUB: RCRACERS 0x00432cd0
void __fastcall AddControl(TBHotspot* p_control)
{
}

// STUB: RCRACERS 0x00432e00
void __fastcall RemoveControl(int p_id, int p_page)
{
}

// STUB: RCRACERS 0x00432f70
void __fastcall ClearControlFlags(unsigned int p_flags, int p_id, int p_page)
{
}

// STUB: RCRACERS 0x00433000
void __fastcall UpdateDialogs(int p_unk)
{
}

// STUB: RCRACERS 0x00433300
void __fastcall PressControl(int p_id, int p_page)
{
}

// STUB: RCRACERS 0x00433450
TBHotspot* __fastcall FindControls(TBHotspot* p_list, int p_page, unsigned int p_flags)
{
    return 0;
}

// STUB: RCRACERS 0x00433540
unsigned int TBHotspot::OnInput(unsigned int p_input)
{
    return 0;
}

// STUB: RCRACERS 0x00433560
void TBHotspot::OnRelease(int p_flags)
{
}

// STUB: RCRACERS 0x00433940
TBFont* __fastcall CreateFontResource(HFONT p_font, int p_unk)
{
    return 0;
}

// STUB: RCRACERS 0x00433cc0
void TBFont::Save(const char* p_name)
{
}

// STUB: RCRACERS 0x00433f30
int TBFont::GetLineHeight()
{
    return 0;
}

// STUB: RCRACERS 0x00436330
void TBBuffer::DrawLine(const TBRect* p_line)
{
}

// STUB: RCRACERS 0x00436480
void TBBuffer::GetClip(TBRect* p_rect)
{
}

// STUB: RCRACERS 0x004365f0
void TBBuffer::SetClip(const TBRect* p_rect)
{
}

// STUB: RCRACERS 0x004369f0
void TBBuffer::SetBackColor(int p_color)
{
}

// STUB: RCRACERS 0x00436ad0
void TBBuffer::AddClip(const TBRect* p_rect, int p_unk)
{
}

// STUB: RCRACERS 0x00436d70
int __fastcall IsAlreadyRunning(const char* p_name)
{
    return 0;
}

// STUB: RCRACERS 0x00437eb0
LRESULT __stdcall LibraryWindowProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    return 0;
}

// STUB: RCRACERS 0x00437f10
LRESULT __stdcall LibraryDialogProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    return 0;
}

// STUB: RCRACERS 0x00438fd0
void ResetMouse()
{
}

// STUB: RCRACERS 0x00438ff0
void __fastcall GetMousePos(TBBuffer* p_buffer, int* p_x, int* p_y)
{
}

// STUB: RCRACERS 0x0043a680
void __fastcall ApplyPalette(TBPalette* p_palette, int p_update)
{
}

// STUB: RCRACERS 0x0043b460
void __fastcall LoadVersion(const char* p_path, int p_index)
{
}

// STUB: RCRACERS 0x0043bda0
void __fastcall ShowControl(int p_id, unsigned char p_hide)
{
}

// STUB: RCRACERS 0x0043c970
void __fastcall LoadStringTable(int p_id, const char* p_path, int p_unk)
{
}

// STUB: RCRACERS 0x0043cc50
TBStringTable* __fastcall FindStringTable(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x0043cc90
const char* __fastcall GetTableString(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x0043e280
void TBFrameList::GetRect(int p_frame, TBRect* p_rect)
{
}

// STUB: RCRACERS 0x004409e0
TBSoundDevice* FindSoundDevice(unsigned int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x00440bb0
char* GetSoundFileName(unsigned int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x00440bd0
void NotifySoundStreamed(unsigned int p_id, int p_value)
{
}

// STUB: RCRACERS 0x00440bf0
WaveData* ReadWave(const char* p_name, int p_headOnly)
{
    return 0;
}

// STUB: RCRACERS 0x0043b480
int FindFile(const char* p_name, char* p_path, int* p_offset, int p_flags)
{
    return 0;
}

// STUB: RCRACERS 0x00440dc0
TBSoundDevice::TBSoundDevice()
{
}

// STUB: RCRACERS 0x00440df0
TBSoundDevice::~TBSoundDevice()
{
}

// STUB: RCRACERS 0x004414d0
int __cdecl UnpackAdpcm(AdpcmState* p_state, int p_size)
{
    return 0;
}

// folded with other empty functions in the original (0x4033d0). reccmp takes one name per address and
// shell/tooltip.cpp has it, so the call in ReadStream stays at 98.59 %
void __cdecl Trace(const char* p_text)
{
}

// called by the menus and the menu bar

struct FontName {
    const char* Get();
};

struct FileWriter : public TBFile {
    void WriteString(const char* p_text, int p_size);
};

struct DirtyList {
    void Add(int p_x, int p_y, int p_width, int p_height, int p_unk);
};

// STUB: RCRACERS 0x00406ff0
void MyEditButton::OnKey(int p_key, int p_char)
{
}

// STUB: RCRACERS 0x004081c0
MyListBox::MyListBox(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file)
{
}

// STUB: RCRACERS 0x00409750
Dialog* __fastcall LoadInterface(const char* p_file, int p_type, MenuHandler p_handler)
{
    return 0;
}

// STUB: RCRACERS 0x00412af0
void __fastcall Unk0x00412af0()
{
}

// STUB: RCRACERS 0x0042b6d0
void __fastcall SelectResolution(unsigned int p_id)
{
}

// STUB: RCRACERS 0x0042d7c0
void __fastcall ShowControlPrefs()
{
}

// STUB: RCRACERS 0x00430350
void Unk0x010dac60::Unk0x00430350(int p_mode, int p_unk)
{
}

// STUB: RCRACERS 0x00437390
void __fastcall RunDialog(Dialog* p_dialog, DLGPROC p_proc, int p_template, int p_x, int p_y)
{
}

// STUB: RCRACERS 0x004393a0
void __fastcall SetCursorShape(HCURSOR p_cursor, int p_priority)
{
}

// STUB: RCRACERS 0x00439d90
void SystemPalette::LoadSystem()
{
}

// STUB: RCRACERS 0x0043bbc0
void FileWriter::WriteString(const char* p_text, int p_size)
{
}

// STUB: RCRACERS 0x0043c800
char* __fastcall FindLast(const char* p_text, char p_char)
{
    return 0;
}

// STUB: RCRACERS 0x0043c880
const char* __fastcall GetFileName(const char* p_path)
{
    return p_path;
}

// STUB: RCRACERS 0x0043cc30
int __fastcall ReleaseStringTable(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x0043d290
int MyTextControl::GetCharWidth(char p_char)
{
    return 0;
}

// STUB: RCRACERS 0x0043d4f0
TBIButton* __fastcall FindEditButton(int p_id)
{
    return 0;
}

// STUB: RCRACERS 0x0043e910
int TBBitmapTextControl::GetWidth(const char* p_text, int p_length)
{
    return 0;
}

// STUB: RCRACERS 0x0043e980
int TBBitmapTextControl::GetHeight(const char* p_text, int p_length)
{
    return 0;
}

// STUB: RCRACERS 0x0043ebb0
TBBitmapFont* __fastcall LoadBitmapFont(const char* p_name, int p_unk)
{
    return 0;
}

// STUB: RCRACERS 0x0043ef40
void DirtyList::Add(int p_x, int p_y, int p_width, int p_height, int p_unk)
{
}

// STUB: RCRACERS 0x0043fe20
const char* __fastcall MakeRelativePath(const char* p_base, const char* p_path)
{
    return p_path;
}

// STUB: RCRACERS 0x00440130
const char* FontName::Get()
{
    return 0;
}

// STUB: RCRACERS 0x0040cd90
void ResetSoundState()
{
}

// STUB: RCRACERS 0x0040d000
void MusicPlayer::OnMessage(UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
}

// STUB: RCRACERS 0x0040d050
void MusicPlayer::Open()
{
}

// STUB: RCRACERS 0x0040d130
void MusicPlayer::Close()
{
}

// STUB: RCRACERS 0x0040d1c0
int MusicPlayer::GetState()
{
    return 0;
}

// STUB: RCRACERS 0x0040d2d0
bool MusicPlayer::Play(int p_track)
{
    return false;
}

// STUB: RCRACERS 0x0040d4b0
void MusicPlayer::Stop()
{
}

// STUB: RCRACERS 0x0040d640
void MusicPlayer::SetVolume(float p_volume)
{
}

// STUB: RCRACERS 0x00416710
void Pickups::Add(const Vector3* p_position, int p_type)
{
}

// STUB: RCRACERS 0x00418820
void Prop::SetPosition(const Vector3* p_position)
{
}

// STUB: RCRACERS 0x00418840
void Prop::SetRotation(const Vector3* p_rotation)
{
}

// STUB: RCRACERS 0x00418bc0
Prop* PropList::Get(int p_number)
{
    return 0;
}

// STUB: RCRACERS 0x0042bcb0
void FatalError()
{
}

// STUB: RCRACERS 0x00432fc0
void RedrawControls(int p_redraw, int p_id, int p_page)
{
}

// STUB: RCRACERS 0x004334f0
int MoveControls(TBBuffer* p_from, TBBuffer* p_to)
{
    return 0;
}

// STUB: RCRACERS 0x00435060
void TBBuffer::DrawImage(const TableImage* p_image, int p_x, int p_y, int p_flags)
{
}

// STUB: RCRACERS 0x004369d0
void TBBuffer::SetOrigin(int p_x, int p_y)
{
}

// STUB: RCRACERS 0x00436e10
void CreateFrameWindow(const char* p_title, WNDPROC p_proc, DWORD p_style, int p_x, int p_y, int p_width,
                       int p_height)
{
}

// STUB: RCRACERS 0x00437150
HWND CreateViewWindow(const char* p_title, WNDPROC p_proc, DWORD p_style, int p_x, int p_y, int p_width,
                      int p_height)
{
    return 0;
}

// STUB: RCRACERS 0x004374c0
LRESULT __stdcall LibraryFrameProc(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam)
{
    return 0;
}

// STUB: RCRACERS 0x00439a40
TBPalette* PaletteColors::CopyColors(const TBPalette* p_source)
{
    return 0;
}

// STUB: RCRACERS 0x00439fe0
TBWinBuffer::TBWinBuffer(int p_width, int p_height, int p_bitsPerPixel, int p_create)
{
}

// STUB: RCRACERS 0x0043a3a0
void TBWinBuffer::SetWindow(HWND p_window)
{
}

// STUB: RCRACERS 0x0043c630
char* CopyStringN(char* p_dest, const char* p_source, int p_size)
{
    return 0;
}

// STUB: RCRACERS 0x0043ed10
TableImage* LoadedTable::GetImage(int p_index)
{
    return 0;
}

// STUB: RCRACERS 0x004407b0
int ChangeDirectory(const char* p_path)
{
    return 0;
}

// STUB: RCRACERS 0x004409c0
void ReleaseSoundDevices()
{
}

// STUB: RCRACERS 0x00440a60
void StopDeviceSound(int p_sound)
{
}

// STUB: RCRACERS 0x00440ac0
int UnloadDeviceSound(int p_sound)
{
    return 0;
}

// STUB: RCRACERS 0x00440b70
int PauseSound(int p_sound, int p_pause)
{
    return 0;
}

// STUB: RCRACERS 0x00440e60
void StopSoundStreams()
{
}

// STUB: RCRACERS 0x00440e80
void OpenWaveDevice(unsigned int p_first, int p_count)
{
}
