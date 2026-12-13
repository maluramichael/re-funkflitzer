#ifndef VDRAW_H
#define VDRAW_H

#include "chaos/io/resblock.h"
#include "math/vector3.h"

struct BitmapSet;
struct ModelData;

// the eye of the menu pages, laid out like the camera of a track file
struct DisplayCamera {
    Vector3 m_position;
    Vector3 m_target;
    float m_fov;
};

// the turning vehicle models on the menu pages, menus/vdraw.cpp of the original; its base holds
// the pictures and models of the file
struct VehicleDisplay : public ResBlock {
    VehicleDisplay();                                                        // 0x431bb0
    ~VehicleDisplay();                                                       // 0x431ba0
    void Open(const char* p_file);                                           // 0x431bc0
    void Close();                                                            // 0x431c10
    void Load(int p_slot, int p_car, int p_color, unsigned char p_computer); // 0x431c20
    void Begin();                                                            // 0x431d30
    void End();                                                              // 0x431df0
    void Draw(int p_slot, int p_x, int p_y);                                 // 0x431e10

    ModelData* m_models[4];    // 0x30
    BitmapSet* m_textures[4];  // 0x40
    DisplayCamera m_camera;    // 0x50
};

extern VehicleDisplay g_vehicleDisplay; // 0x10dad68

#endif
