#include "sim/grid.h"

#include <algorithm>
#include <cmath>

#include "sim/x87.h"

namespace funk::sim {

namespace {

// (p - origin) * scale in double: the x87 unit does not round the difference to float
double cells(float p, float origin, float scale) {
    return (static_cast<double>(p) - origin) * scale;
}

// The cell a position is in. No grid is wider than 1 << 14 cells: a position further out than kFarAway is outside in
// any case, and stays a number the callers can still add to and shift.
int whole_cell(double position) {
    constexpr double kFarAway = 1 << 16;
    if (!(position > -kFarAway)) return -(1 << 16);  // also for a position that is not a number
    return static_cast<int>(std::floor(std::min(position, kFarAway)));
}

}  // namespace

// 0x00414920 Grid::GetHeight
float Grid::height_at(std::int64_t index) const {
    if (index < 0 || static_cast<std::size_t>(index) >= g_.heights.size()) return g_.base_height;
    return g_.height_at(static_cast<std::size_t>(index));
}

// 0x00414950 Grid::IsOutside
bool Grid::is_outside(const Vec3& p) const {
    return !is_inside(p);
}

// 0x00414ca0 Grid::IsInside
bool Grid::is_inside(const Vec3& p) const {
    const int x = x87::ftol(cells(p.x, g_.origin_x, g_.scale));
    const int y = x87::ftol(cells(p.y, g_.origin_y, g_.scale));
    return x >= 0 && x < g_.width - 1 && y >= 0 && y < g_.height - 1;
}

// 0x004149b0 Grid::GetHeight
float Grid::get_height(const Vec3& p) const {
    return to_float(get_height_exact(p));
}

double Grid::get_height_exact(const Vec3& p) const {
    // x stays in the register, y is stored as float first (machine code)
    const double x_cells = cells(p.x, g_.origin_x, g_.scale);
    float y = to_float(cells(p.y, g_.origin_y, g_.scale));
    // the nearest corner, not the one below: the fractions run from -0.5 to 0.5 (__ftol rounds)
    const int cell_x = x87::ftol(x_cells);
    const int cell_y = x87::ftol(y);
    const float x = to_float(x_cells - cell_x);
    const std::int64_t index = index_of(cell_x, cell_y);
    y -= static_cast<float>(cell_y);
    const double h0 = height_at(index);
    const double h1 = height_at(index + 1);
    const double h2 = height_at(index + g_.width);
    // the last height stays in the register: the sum with the base is not rounded to float
    const double h3 = height_at_exact(index + 1 + g_.width);
    const double rest_y = 1.0f - y;
    const double rest_x = 1.0f - x;
    const double near = rest_y * h0 + h2 * y;
    const double far = rest_y * h1 + h3 * y;
    return rest_x * near + far * x;
}

// 0x00414aa0 Grid::GetNormal
void Grid::get_normal(const Vec3& p, Vec3& normal) const {
    // written after the machine code: the last height, z of both edges and y of the cross product stay in the
    // register, and the length takes z once unrounded and once rounded
    const Vec3 a{p.x, to_float(static_cast<double>(p.y) - 1.0f), to_float(get_height(Vec3{p.x, p.y - 1.0f, 0.0f}))};
    const Vec3 b{to_float(static_cast<double>(p.x) - 1.0f), to_float(static_cast<double>(p.y) + 1.0f), 0.0f};
    const Vec3 c{to_float(static_cast<double>(p.x) + 1.0f), b.y, 0.0f};
    const float b_z = get_height(b);
    const double c_z = get_height_exact(c);
    const float vx = to_float(static_cast<double>(c.x) - a.x);
    const float vy = to_float(static_cast<double>(c.y) - a.y);
    const double vz = c_z - a.z;
    const float ux = to_float(static_cast<double>(b.x) - a.x);
    const float uy = to_float(static_cast<double>(b.y) - a.y);
    const double uz = static_cast<double>(b_z) - a.z;
    const float nx = to_float(uz * vy - uy * vz);
    const double ny = vz * ux - uz * vx;
    const double nz = static_cast<double>(uy) * vx - static_cast<double>(vy) * ux;
    const float nz_f = to_float(nz);
    const double length = std::sqrt((nz * nz_f + ny * ny) + static_cast<double>(nx) * nx);
    if (length == 0) {  // so far outside that a step of 1 is lost in the float
        normal = Vec3{0.0f, 0.0f, 1.0f};
        return;
    }
    const float factor = to_float(1.0f / length);
    normal.x = to_float(static_cast<double>(nx) * factor);
    normal.y = to_float(ny * factor);
    normal.z = to_float(static_cast<double>(nz_f) * factor);
}

// 0x00414bf0 Grid::GetType
int Grid::get_type(const Vec3& p) const {
    const std::int64_t index = get_index(p);
    if (index < 0 || static_cast<std::size_t>(index) >= g_.types.size()) return 0;
    return g_.types[static_cast<std::size_t>(index)];
}

// 0x00414c10 Grid::GetIndex
std::int64_t Grid::get_index(const Vec3& p) const {
    const int x = x87::ftol(cells(p.x, g_.origin_x, g_.scale));
    const int y = x87::ftol(cells(p.y, g_.origin_y, g_.scale));
    return index_of(x, y);
}

// 0x00414c50 Grid::GetCell
Cell Grid::get_cell(const Vec3& p) const {
    return Cell{whole_cell(cells(p.x, g_.origin_x, g_.scale)), whole_cell(cells(p.y, g_.origin_y, g_.scale))};
}

int Grid::type_at(int x, int y) const {
    const std::int64_t index = index_of(x, y);
    if (index < 0 || static_cast<std::size_t>(index) >= g_.types.size()) return 0;
    return g_.types[static_cast<std::size_t>(index)];
}

double Grid::height_at_exact(std::int64_t index) const {
    if (index < 0 || static_cast<std::size_t>(index) >= g_.heights.size()) return g_.base_height;
    return g_.heights[static_cast<std::size_t>(index)] * (1.0 / 256.0) + g_.base_height;
}

double Grid::height_at_cell_exact(int x, int y) const {
    return height_at_exact(index_of(x, y));
}

float Grid::height_at_cell(int x, int y) const {
    return height_at(index_of(x, y));
}

}  // namespace funk::sim
