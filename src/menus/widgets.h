#ifndef WIDGETS_H
#define WIDGETS_H

#include "chaos/graph/surface.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/gui/button.h"
#include "chaos/gui/textlayout.h"
#include "menus/tracklist.h"
#include "sim/track.h"

// The parts of the library that the menus of the game use, not rebuilt yet.
// Class names from the RTTI of the original, method names invented.

// a font resource
class TBFont {
public:
    virtual void Release();
    int GetWidth(const char* p_text, int p_length, unsigned char p_kerning); // 0x433e50
    int GetHeight(const char* p_text, int p_length);                         // 0x433ee0
    void DrawString(TBBuffer* p_buffer, const char* p_text, int p_x, int p_y, int p_length); // 0x433f50
    int GetLineHeight();           // 0x433f30
    bool Save(const char* p_name); // 0x433cc0
};

// VTABLE: RCRACERS 0x00462468
class TBFontTextControl : public TBTextControl {
public:
    TBFontTextControl(TBFont* p_font) : TBTextControl(0, 7)
    {
        m_font = p_font;
    }

    ~TBFontTextControl() {}
    virtual int GetWidth(const char* p_text, int p_length);
    virtual int GetHeight(const char* p_text, int p_length);
    virtual void DrawString(const char* p_text, int p_x, int p_y, int p_length);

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
#ifndef SHELL_PROGINTERFACE_H // shell/proginterface.h has the full class
class TBInterface {
public:
    int m_unk0x00;
    int m_unk0x04;
};
#endif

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
