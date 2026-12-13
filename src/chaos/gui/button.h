#ifndef BUTTON_H
#define BUTTON_H

#include <string.h>

class TBFile;
class TBIPage;
class TBBuffer;
struct _PROPSHEETPAGEA;

// left, top, width and height of a part of the screen, name from the RTTI of the original
class TBRect {
public:
// The shell needs a rectangle that starts empty and has a destructor (DropButton, its exception
// states). chaos/gui/textlayout.cpp takes it without both: its static box only matches like that.
#ifdef TBRECT_PLAIN
    TBRect() {}
#else
    TBRect() : m_x(0), m_y(0), m_width(0), m_height(0) {}
    ~TBRect() {}
#endif
    TBRect(int p_x, int p_y, int p_width, int p_height) : m_x(p_x), m_y(p_y), m_width(p_width), m_height(p_height) {}

    // p_x and p_y are on the same page
    int Contains(int p_x, int p_y) const
    {
        if (p_x >= m_x && p_x < m_width + m_x && p_y >= m_y && p_y < m_height + m_y) {
            return 1;
        }

        return 0;
    }

    int m_x;      // 0x00
    int m_y;      // 0x04
    int m_width;  // 0x08
    int m_height; // 0x0c
};

class TBIButton;

// an area of a page that is drawn and takes input, name from the RTTI; SIZE 0x4c
// VTABLE: RCRACERS 0x00462480
class TBHotspot : public TBRect {
public:
// only for chaos/gui/tbibutton.cpp: the constructor of TBIButton has the body inline
#ifdef TBHOTSPOT_INLINE
    TBHotspot() { memset(&m_next, 0, 0x38); }
#else
    TBHotspot(); // 0x403540
#endif

    virtual void Draw() {}                              // vtable+0x00
    virtual unsigned int OnInput(unsigned int p_input); // vtable+0x04
    virtual int OnRelease(int p_flags);                 // vtable+0x08

    TBHotspot* m_next;      // 0x14, all of them
    TBHotspot* m_previous;  // 0x18
    TBHotspot* m_nextFound; // 0x1c, the result of FindControls
    int m_id;               // 0x20
    int m_type;             // 0x24, 4 = edit field
    int m_unk0x28;          // 0x28, the page number
    int m_unk0x2c;          // 0x2c
    unsigned int m_flags;   // 0x30
    int m_redraw;           // 0x34, has to be drawn again
    int m_unk0x38;          // 0x38
    TBBuffer* m_surface;    // 0x3c, the page it sits on
    void(__fastcall* m_draw)(TBHotspot* p_control);                // 0x40
    void(__fastcall* m_onClick)(TBIButton* p_button, int p_input); // 0x44
    void(__fastcall* m_onRelease)(int p_id, int p_flags);          // 0x48
};

// name from the RTTI of the original (TBIButton : TBHotspot : TBRect), SIZE 0x70
// VTABLE: RCRACERS 0x004624c8
class TBIButton : public TBHotspot {
public:
    TBIButton(TBIPage* p_page, int p_type, TBFile* p_file);

    virtual void Draw();                                                 // vtable+0x00
    virtual unsigned int OnInput(unsigned int p_input);                  // vtable+0x04
    virtual int OnRelease(int p_flags);                                  // vtable+0x08
    virtual ~TBIButton() {}                                              // vtable+0x0c
    virtual void Move(int p_dx, int p_dy, unsigned char p_keepOrigin);   // vtable+0x10
    virtual void Resize(int p_dx, int p_dy, unsigned char p_keepOrigin); // vtable+0x14
    virtual void Measure(int p_frame, TBRect* p_rect);                   // vtable+0x18
    virtual void Enable(unsigned char p_enable);                         // vtable+0x1c
    virtual int GetPropertyPage(_PROPSHEETPAGEA* p_page);                // vtable+0x20
    virtual bool Save(TBFile* p_file);                                   // vtable+0x24

    TBFile* m_file; // 0x4c, the page file with the pictures
    int m_unk0x50;
    unsigned int m_firstFrame; // 0x54
    unsigned int m_frameCount; // 0x58
    int m_unk0x5c;             // 0x5c
    unsigned int m_frame;      // 0x60
    int m_originX;             // 0x64
    int m_originY;             // 0x68
    int m_state;               // 0x6c, what it means depends on the class
};

// VTABLE: RCRACERS 0x00463804
class TBIPushButton : public TBIButton {
public:
    TBIPushButton(TBIPage* p_page, int p_type, TBFile* p_file);
    virtual unsigned int OnInput(unsigned int p_input);
    virtual int GetPropertyPage(_PROPSHEETPAGEA* p_page);
};

// switches between its states with every click, m_state is the current one
// VTABLE: RCRACERS 0x00463700
class TBIToggleButton : public TBIButton {
public:
// only for shell/radiobutton.cpp, which builds on it
#ifdef TBITOGGLE_CONSTRUCTOR
    TBIToggleButton(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file) {}
#endif
    virtual unsigned int OnInput(unsigned int p_input);
};

// state of the mouse and the keyboard while the pages are used (chaos/input/mouse.cpp),
// the pointer positions are in chaos/input/mouse.h
extern int g_mouseButtons[3];        // 0x10dbf50, left, right and middle button
#define g_unk0x010dbf50 g_mouseButtons[0] // buttons held down
#define g_unk0x010dbf54 g_mouseButtons[1]
extern int g_unk0x010dbf4c;          // != 0: the pointer position counts
extern TBBuffer* g_unk0x010dbf78;     // page under the pointer
extern TBIButton* g_activeButton;

#endif
