// Placeholders for functions the shell calls and that are not rebuilt yet, like src/stubs.cpp.
// proginterface.h comes first: it replaces the short TBInterface of menus/widgets.h.
#include "shell/proginterface.h"
#include "shell/gamescreen.h"

#include "shell/app.h"
#include "shell/listbox.h"
#include "shell/myeditbutton.h"
#include "shell/scrollbar.h"
#include "shell/updates.h"

// STUB: RCRACERS 0x00440200
TBInterface::TBInterface()
{
}

// STUB: RCRACERS 0x00440230
TBIButton* TBInterface::CreateButton(int p_type, TBFile* p_file)
{
    return 0;
}

// STUB: RCRACERS 0x00440330
void TBInterface::Unk0x04()
{
}

// STUB: RCRACERS 0x004403a0
void TBInterface::Unk0x08()
{
}

// STUB: RCRACERS 0x00440410
int TBInterface::Load(const char* p_path, int p_flags)
{
    return 0;
}

// STUB: RCRACERS 0x00440750
void TBInterface::SetBuffer(TBBuffer* p_buffer)
{
}

// STUB: RCRACERS 0x004406f0
void TBInterface::Clear()
{
}

// STUB: RCRACERS 0x00440850
void __fastcall GetDirectory(int p_drive, char* p_path)
{
}

// STUB: RCRACERS 0x00440820
const char* __fastcall GetDirectoryOfPath(const char* p_path)
{
    return 0;
}

// with the arguments the original passes, the function is empty
void __cdecl Trace(const char* p_format, ...)
{
}

// STUB: RCRACERS 0x0043c740
int __fastcall CompareText(const char* p_a, const char* p_b)
{
    return 0;
}

// STUB: RCRACERS 0x0043f460
void PendingUpdates::Show(void* p_buffer)
{
}

// STUB: RCRACERS 0x0043d7d0
void __fastcall EraseControl(int p_id)
{
}

// STUB: RCRACERS 0x0043e170
int TBFrameMarkers::GetMarker(int p_frame)
{
    return 0;
}

// STUB: RCRACERS 0x00438ee0
void UpdateInput()
{
}

// STUB: RCRACERS 0x0043bed0
int __fastcall FindKeyControl(int p_key, unsigned int p_flags)
{
    return 0;
}

// STUB: RCRACERS 0x004334a0
TBHotspot* __fastcall FindControlUnderMouse(TBHotspot* p_list)
{
    return 0;
}

// STUB: RCRACERS 0x0043bc00
bool __fastcall FileExists(const char* p_path, unsigned char p_unk)
{
    return 0;
}

// STUB: RCRACERS 0x004408c0
char* __fastcall GetFullPath(int p_drive, const char* p_path)
{
    return 0;
}

// GLOBAL: RCRACERS 0x010dbf7c
int g_keyModifiers;

// GLOBAL: RCRACERS 0x010db690
char g_unk0x010db690[sizeof(TBPalette)];
