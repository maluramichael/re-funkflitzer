#pragma once
// Drawing a model part into the race view (ModelData::DrawPart, src/sim/model.cpp): vertices through the part's own
// turn and the model's placement into the world, projected by the track camera, then textured triangles, a stippled
// shadow, wire lines or a line strip, all depth tested against the view's depth table.
#include "data/bitmap.h"
#include "data/model.h"
#include "gfx/camera.h"
#include "gfx/surface.h"

namespace funk {

// Where a model is (ModelTransform, src/sim/vmodel.h). The rotation is already in the renderer's axis order.
struct ModelTransform {
    int frame = 0;  // of the key frames and meshes, 0 = the part itself
    Vec3 position;
    Matrix3 rotation{};
    int shadow = 0;  // 1: the faces filled with the shadow colour, stippled
    int color = 0;   // of models without faces
};

// The view a part is drawn into: surface, camera and the backdrop pixel at the view's top left.
struct RaceTarget {
    Surface& surface;
    const Camera& camera;
    int scroll_x = 0;
    int scroll_y = 0;
    int shadow_color = 0;        // g_fixedColorIndex[0]
    bool drawing_model = false;  // g_drawingModel: a face-less part is a closed loop instead of a strip
};

// Part `part` (1 to parts.size() - 1) of `model`. `part_transform` turns the part about its pivot; null takes the key
// frame of transform.frame, if the part has key frames. The texture is the one set on the surface.
void draw_part(RaceTarget& target, const Model& model, int part, const ModelTransform& transform,
               const ModelKey* part_transform);

// The palette entry closest to (red, green, blue) among entries 10 to 244 (FindColor, 0x0044efe0).
int find_color(const Palette& palette, int red, int green, int blue);

}  // namespace funk
