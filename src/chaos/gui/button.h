#ifndef BUTTON_H
#define BUTTON_H

class TBFile;
class TBIPage;
class TBBuffer;
struct _PROPSHEETPAGEA;

// left, top, width and height of a part of the screen, name from the RTTI of the original
class TBRect {
public:
    TBRect() {}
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

// name from the RTTI of the original (TBIButton : TBHotspot : TBRect), SIZE 0x70
// VTABLE: RCRACERS 0x004624c8
class TBIButton : public TBRect {
public:
    TBIButton(TBIPage* p_page, int p_type, TBFile* p_file);

    virtual void Draw();                                                 // vtable+0x00
    virtual unsigned int OnInput(unsigned int p_input);                  // vtable+0x04
    virtual void OnRelease(int p_flags);                                 // vtable+0x08
    virtual ~TBIButton() {}                                              // vtable+0x0c
    virtual void Move(int p_dx, int p_dy, unsigned char p_keepOrigin);   // vtable+0x10
    virtual void Resize(int p_dx, int p_dy, unsigned char p_keepOrigin); // vtable+0x14
    virtual void Unk0x18();                                              // vtable+0x18
    virtual void Enable(unsigned char p_enable);                         // vtable+0x1c
    virtual int GetPropertyPage(_PROPSHEETPAGEA* p_page);                // vtable+0x20
    virtual bool Save(TBFile* p_file);                                   // vtable+0x24

    char m_unk0x14[0x0c];
    int m_id;             // 0x20
    int m_type;           // 0x24, 4 = edit field
    int m_unk0x28;        // 0x28
    int m_unk0x2c;        // 0x2c
    unsigned int m_flags; // 0x30
    int m_redraw;         // 0x34, has to be drawn again
    int m_unk0x38;        // 0x38
    TBBuffer* m_surface;  // 0x3c, the page it sits on
    char m_unk0x40[0x04];
    void(__fastcall* m_onClick)(TBIButton* p_button, int p_input); // 0x44
    void(__fastcall* m_onRelease)(int p_id, int p_flags);          // 0x48
    char m_unk0x4c[0x08];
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
};

// switches between its states with every click, m_state is the current one
class TBIToggleButton : public TBIButton {
public:
    virtual unsigned int OnInput(unsigned int p_input);
};

// state of the mouse and the keyboard while the pages are used
extern int g_unk0x010dbf50;          // buttons held down
extern int g_unk0x010dbf4c;          // != 0: the pointer position counts
extern TBBuffer* g_unk0x010dbf78;     // page under the pointer
extern int g_unk0x010dbf88;          // pointer x
extern int g_unk0x010dbf8c;          // pointer y
extern TBIButton* g_activeButton;

#endif
