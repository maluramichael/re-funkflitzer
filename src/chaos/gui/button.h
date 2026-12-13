#ifndef BUTTON_H
#define BUTTON_H

class TBFile;
class TBIPage;

class TBBuffer;

// left, top and size of a part of the screen, name from the RTTI of the original
class TBRect {
public:
    int m_x;      // 0x00
    int m_y;      // 0x04
    int m_width;  // 0x08
    int m_height; // 0x0c
};

// name from the RTTI of the original (TBIButton : TBHotspot : TBRect), only the fields rebuilt code uses
class TBIButton : public TBRect {
public:
    TBIButton(TBIPage* p_page, int p_type, TBFile* p_file);
    virtual void Draw() {}

    char m_unk0x14[0x0c];
    int m_id; // 0x20
    char m_unk0x24[0x0c];
    unsigned int m_flags; // 0x30
    int m_redraw;         // 0x34
    int m_unk0x38;        // 0x38
    TBBuffer* m_surface;  // 0x3c
    char m_unk0x40[0x14];
    int m_firstFrame; // 0x54
    int m_frameCount; // 0x58
    int m_unk0x5c;    // 0x5c
    int m_frame;      // 0x60
};

// VTABLE: RCRACERS 0x00463804
class TBIPushButton : public TBIButton {
public:
    TBIPushButton(TBIPage* p_page, int p_type, TBFile* p_file);
};

#endif
