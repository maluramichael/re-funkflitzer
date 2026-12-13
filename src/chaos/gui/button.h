#ifndef BUTTON_H
#define BUTTON_H

class TBFile;
class TBIPage;

// name from the RTTI of the original, only what TBIPushButton needs
class TBIButton {
public:
    TBIButton(TBIPage* p_page, int p_type, TBFile* p_file);
    virtual void Unk0x00() {}

    char m_unk0x04[0x2c];
    unsigned int m_flags; // 0x30
};

// VTABLE: RCRACERS 0x00463804
class TBIPushButton : public TBIButton {
public:
    TBIPushButton(TBIPage* p_page, int p_type, TBFile* p_file);
};

#endif
