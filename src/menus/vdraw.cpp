// the turning vehicle models on the menu pages, the original is menus/vdraw.cpp
#include "menus/vdraw.h"

#include "chaos/common.h"
#include "chaos/graph/bitmap.h"
#include "chaos/graph/palette.h"
#include "chaos/io/resource.h"
// Draw calls SetIdentity, its copy sits behind the props
#define MATRIX_IDENTITY_OUT_OF_LINE
#include "math/rotation.h"
#include "sim/dirty.h"
#include "sim/track.h"
#include "sim/vmodel.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\menus\\vdraw.cpp"

extern const char* g_dataPaths[];       // 0x468dc4
extern unsigned short g_backdrop[];     // 0x894528, the depth table of the display uses it

// the angles the models are turned by, only the third one changes
struct DisplayAngles : public Vector3 {
    DisplayAngles()
    {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    }
    ~DisplayAngles() {}
};

inline DisplayAngles* DisplayRotation()
{
    static DisplayAngles rotation;
    return &rotation;
}

// one shared temporary for all three swaps, as the load order of the original shows
inline void SwapAxes(Matrix3& p_matrix)
{
    float v;

    v = p_matrix.m[1];
    p_matrix.m[1] = p_matrix.m[2];
    p_matrix.m[2] = v;
    v = p_matrix.m[4];
    p_matrix.m[4] = p_matrix.m[6];
    p_matrix.m[6] = v;
    v = p_matrix.m[5];
    p_matrix.m[5] = p_matrix.m[7];
    p_matrix.m[7] = v;
}

// GLOBAL: RCRACERS 0x010dad68
VehicleDisplay g_vehicleDisplay;

// SYNTHETIC: RCRACERS 0x00431b60
// $E5

// SYNTHETIC: RCRACERS 0x00431b70
// $E2

// SYNTHETIC: RCRACERS 0x00431b80
// $E4

// SYNTHETIC: RCRACERS 0x00431b90
// $E3

// FUNCTION: RCRACERS 0x00431ba0
VehicleDisplay::~VehicleDisplay()
{
}

// FUNCTION: RCRACERS 0x00431bb0
VehicleDisplay::VehicleDisplay()
{
}

// FUNCTION: RCRACERS 0x00431bc0
void VehicleDisplay::Open(const char* p_file)
{
    memset(m_models, 0, sizeof(m_models));
    memset(m_textures, 0, sizeof(m_textures));

    if (!ResBlock::Open(p_file, g_dataPaths)) {
        Assert(SOURCE_FILE, 14, "", 1);
    }
}

// FUNCTION: RCRACERS 0x00431c10
void VehicleDisplay::Close()
{
    ResBlock::Close();
}

// computer players have their own pictures, named by letters; a car without a model of its own
// colour takes the plain one
// FUNCTION: RCRACERS 0x00431c20
void VehicleDisplay::Load(int p_slot, int p_car, int p_color, unsigned char p_computer)
{
    char name[20];

    if (p_computer) {
        sprintf(name, "%s%c.mod", g_carTypes[p_car].m_name, p_color + 0x40);
    } else {
        sprintf(name, "%s%d.mod", g_carTypes[p_car].m_name, p_color);
    }

    m_models[p_slot] = (ModelData*) g_resources.Find(name, 0);

    if (!m_models[p_slot]) {
        sprintf(name, "%s.mod", g_carTypes[p_car].m_name);
        m_models[p_slot] = (ModelData*) g_resources.Find(name, 1);
    }

    if (p_computer) {
        sprintf(name, "%s%c.bmx", g_carTypes[p_car].m_name, p_color + 0x40);
    } else {
        sprintf(name, "%s%d.bmx", g_carTypes[p_car].m_name, p_color);
    }

    m_textures[p_slot] = (BitmapSet*) Find(name, 1);
}

// switches the renderer over to the menu page
// FUNCTION: RCRACERS 0x00431d30
void VehicleDisplay::Begin()
{
    Read("vehicle.plx", 1, g_track.m_palette, sizeof(g_track.m_palette));
    FindFixedColors((const tagPALETTEENTRY*) g_track.m_palette);
    SetBackdropSize(2400, 1800);
    g_screen.Open(0, 800, 600, 0);
    g_screen.m_second.Create(g_screen.m_first.m_width * 2, g_screen.m_first.m_height, 0);
    g_screen.m_second.m_pixels = (unsigned char*) g_backdrop;
    g_screen.Lock();

    Vector3& position = m_camera.m_position;
    position.x = -28.1038f;
    position.y = -186.051f;
    position.z = 205.562f;
    m_camera.m_target.x = -26.0444f;
    m_camera.m_target.y = 49.9385f;
    m_camera.m_target.z = -105.145f;
    m_camera.m_fov = 45.1949f;
    g_track.m_camera.SetModel(&m_camera);
}

// FUNCTION: RCRACERS 0x00431df0
void VehicleDisplay::End()
{
    g_screen.Unlock();
    g_screen.Flip();
}

// one step of the turning model of p_slot at p_x, p_y, slot 0 turns all of them
// FUNCTION: RCRACERS 0x00431e10
void VehicleDisplay::Draw(int p_slot, int p_x, int p_y)
{
    unsigned short* line =
        (unsigned short*) (g_screen.m_second.m_pixels + g_screen.m_second.m_lines[p_y - 50]) + p_x - 50;

    for (int y = 0; y < 100; y++) {
        memset(line, 0xff, 100 * sizeof(unsigned short));
        line += g_screen.m_second.m_pitch >> 1;
    }

    DisplayAngles* rotation = DisplayRotation();

    if (p_slot == 0) {
        rotation->z += 0.10471976f;
    }

    BitmapSet* texture = m_textures[p_slot];
    ModelData* model = m_models[p_slot];
    g_screen.SetTexture(texture->GetFrame(0));

    g_scrollX = g_backdropPitch / 2 - p_x;
    g_scrollY = g_backdropHeight / 2 - p_y;

    ModelTransform transform;
    transform.m_frame = 3;
    Vector3& direction = transform.m_position;
    direction.x = g_track.m_camera.m_target.x;
    direction.y = g_track.m_camera.m_target.y;
    direction.z = g_track.m_camera.m_target.z;
    direction.x -= g_track.m_camera.m_position.x;
    direction.y -= g_track.m_camera.m_position.y;
    direction.z -= g_track.m_camera.m_position.z;
    float factor =
        315.0f / (float) sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    direction.x *= factor;
    direction.y *= factor;
    direction.z *= factor;
    direction.x = g_track.m_camera.m_position.x + direction.x;
    direction.y = g_track.m_camera.m_position.y + direction.y;
    direction.z = g_track.m_camera.m_position.z + direction.z;
    transform.m_rotation.SetRotation(*rotation);
    SwapAxes(transform.m_rotation);
    transform.m_shadow = 0;
    transform.m_color = g_fixedColorIndex[16];

    int count = model->m_partCount;

    for (int part = 1; part <= count; part++) {
        model->DrawPart(part, &transform, 0);
    }

    g_screen.SetTexture(0);
}

// SYNTHETIC: RCRACERS 0x004321c0
// `DisplayRotation'::`2'::rotation
