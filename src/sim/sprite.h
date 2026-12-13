#ifndef SPRITE_H
#define SPRITE_H

#include "math/vector3.h"

struct BitmapSet;

// an animated picture on the track or on screen, name invented, SIZE 0x30
struct Sprite {
    void Load();
    void Release();
    void Draw();
    // the properties 600 to 607 of the scripts
    int GetValue(int p_id);
    void SetValue(int p_id, int p_value);
    // 0 takes the sprite out of the world, it then sticks to the screen
    void SetPosition(const Vector3* p_position);
    void SetFrame(int p_frame);
    void NextFrame();

    int m_number;             // 0x00, of the file in the track directory
    int m_layer;              // 0x04, negative ones are drawn over the models
    int m_frameCount;         // 0x08
    BitmapSet* m_bitmaps;     // 0x0c, "bmx"
    BitmapSet* m_masks;       // 0x10, "zbx", 0 = none
    unsigned int m_flags;     // 0x14, 1 = in the world, 2 = shown, 4 = free unless wanted, 8 = stippled
    unsigned int m_frame;     // 0x18, from 1, 0 = hidden
    unsigned int m_size;      // 0x1c, radius in the world
    Vector3 m_position;       // 0x20
    Sprite* m_next;           // 0x2c, drawing order
};

// all sprites of a track, name invented
struct SpriteList {
    void Sort();
    void Load(); // only sorts
    void Release();
    void Prepare();
    void DrawBelow(); // layer >= 0
    void DrawAbove(); // layer < 0

    Sprite* m_sprites; // 0x00, the first one only heads the drawing order
    int m_count;       // 0x04
};

extern SpriteList g_sprites; // 0x10d29e8

#endif
