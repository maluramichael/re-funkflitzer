#ifndef VDRAW_H
#define VDRAW_H

// the turning vehicle models on the menu pages, menus/vdraw.cpp of the original, not rebuilt yet
struct VehicleDisplay {
    void Open(const char* p_file); // 0x431bc0
    void Close();                  // 0x431c10
    void Load(int p_slot, int p_car, int p_color, unsigned char p_computer); // 0x431c20
    void Begin();                                                           // 0x431d30
    void End();                                                             // 0x431df0
    void Draw(int p_slot, int p_x, int p_y);                                // 0x431e10

    char m_unk0x00[0x6c];
};

extern VehicleDisplay g_vehicleDisplay; // 0x10dad68

#endif
