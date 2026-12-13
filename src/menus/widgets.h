#ifndef WIDGETS_H
#define WIDGETS_H

#include "chaos/graph/palette.h"
#include "chaos/graph/surface.h"
#include "chaos/gui/button.h"
#include "menus/tracklist.h"
#include "sim/track.h"

// The parts of the library that the menus of the game use, not rebuilt yet.
// Class names from the RTTI of the original, method names invented.

// TBPalette of chaos/graph/palette.h, one more declaration there changes the code of Track::OnLoading
struct TBPaletteSearch : public TBPalette {
    // the entry closest to p_color among p_count entries from p_first on
    int FindNearest(const tagPALETTEENTRY* p_color, int p_first, int p_count); // 0x439c20
};

// a surface that can be drawn into, g_winBuffer points to the current one
class TBBuffer {
public:
    virtual void Unk0x00();
    virtual void Unk0x04();
    virtual void Unk0x08();
    virtual void Unk0x0c();
    virtual void Unk0x10();
    virtual void Unk0x14();
    virtual void DrawRect(TBRect* p_rect);

    void SetColor(int p_color);  // 0x436820
    void SetMode(int p_mode);    // 0x4368e0
    void ClearMode(int p_mode);  // 0x436960
    TBBuffer* Select();          // 0x434c90, returns the previous one

    void DrawControl(class TBTextControl* p_control);

    char m_unk0x04[0x0c];
    TBPaletteSearch* m_palette; // 0x10
};

// a font resource
class TBFont {
public:
    virtual void Release();
    int GetWidth(const char* p_text, int p_length, unsigned char p_kerning); // 0x433e50
    int GetHeight(const char* p_text, int p_length);                         // 0x433ee0
    void DrawString(TBBuffer* p_buffer, const char* p_text, int p_x, int p_y, int p_length); // 0x433f50
};

// a text in a box
class TBTextControl : public TBRect {
public:
    TBTextControl(const char* p_text, unsigned int p_flags); // 0x43d060
    ~TBTextControl() {}

    virtual void Unk0x00();
    virtual void Unk0x04();
    virtual void Unk0x08();
    virtual void Draw();

    const char* m_text;   // 0x14
    unsigned int m_flags; // 0x18
    int m_firstLine;      // 0x1c
};

// VTABLE: RCRACERS 0x00462468
class TBFontTextControl : public TBTextControl {
public:
    TBFontTextControl(TBFont* p_font) : TBTextControl(0, 7)
    {
        m_font = p_font;
    }

    virtual void Unk0x04();
    virtual void Unk0x08();

    TBFont* m_font; // 0x20
};

inline void TBBuffer::DrawControl(TBTextControl* p_control)
{
    if (p_control) {
        TBBuffer* previous = Select();
        p_control->Draw();
        previous->Select();
    }
}

// a page of controls loaded from a .tbi file
struct TBInterface {
    int m_unk0x00;
    int m_unk0x04;
};

typedef void(__fastcall* DrawHandler)(TBIButton* p_button);
typedef int(__fastcall* ChangeHandler)(TBIButton* p_button, int p_event);

// handlers of the control p_id of the loaded page
void __fastcall SetHandlers(int p_id, DrawHandler p_draw, ChangeHandler p_change, MenuHandler p_click); // 0x433510
int __fastcall SetControlFlags(int p_flags, int p_id, int p_type);                                     // 0x432f20
int __fastcall SetButtonFrame(int p_id, int p_frame);                                                  // 0x43daa0

// a button that steps through p_choices (ids, 0 terminated), *p_value is the index of the chosen one
int __fastcall OnChoice(TBIButton* p_button, int p_event, const int* p_choices, int* p_value); // 0x42d7d0
// a slider from 0 to p_max
int __fastcall OnSlider(TBIButton* p_button, int p_event, int* p_value, int p_max); // 0x42d890

TBFont* __fastcall LoadFont(const char* p_name);  // 0x433620
void __fastcall CloseDialog();                    // 0x402c20
int __fastcall Wait(int p_time, int p_iconified); // 0x43aaf0, handles the window messages meanwhile
void __fastcall ShowExitDialog(int p_unused);     // 0x42bc80
void __fastcall TranslateText(char* p_text);      // 0x42b1c0, to the language of the game
int __fastcall GetColorIndex(unsigned int p_rgb); // 0x429070

// the main menu, not rebuilt yet
int __fastcall OnMainMenu(int p_id, int p_value);   // 0x405470
void __fastcall SetupMainMenu(TBInterface* p_page); // 0x405200

// menutext.cpp
void __fastcall DrawShadowedText(TBFont* p_font, const char* p_text, int p_x, int p_y, int p_color, int p_shadow);
void __fastcall DrawRgbText(TBFont* p_font, const char* p_text, int p_x, int p_y, int p_rgb);
void __fastcall DrawStyledText(TBFont* p_font, const char* p_text, int p_x, int p_y, int p_style);

#endif
