#ifndef VIEW_H
#define VIEW_H

struct Vehicle;

// the part of the screen of one player, name invented, SIZE 0x28
struct View {
    Vehicle* GetVehicle();
    // bit 1 marks the computer players, the shape of the test is the one of the original
    int IsHuman() const { return (unsigned char) ~(m_flags >> 1) & 1; }
    bool IsComputer() const { return (m_flags & 2) == 2; }
    bool IsFinished() const { return (m_flags & 1) == 1; }

    unsigned int m_flags; // 0x00
    int m_vehicle;        // 0x04
    int m_number;         // 0x08
    char* m_name;         // 0x0c
    int m_unk0x10;        // 0x10
    int m_unk0x14;        // 0x14
    int m_unk0x18;        // 0x18
    int m_unk0x1c;        // 0x1c
    int m_unk0x20;        // 0x20
    int m_unk0x24;        // 0x24
};

// up to four views, name invented
struct ViewList {
    void Reset();
    void Clear();
    View* Add(const char* p_name, int p_unk0x10, int p_unk0x14, int p_unk0x18);

    View m_views[4];      // 0x00
    unsigned int m_count; // 0xa0
};

extern ViewList g_views; // 0x10d2b28

#endif
