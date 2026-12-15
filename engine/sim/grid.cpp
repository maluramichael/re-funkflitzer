#include "sim/grid.h"

namespace funk::sim {

namespace {

// (p - origin) * scale in double: the x87 unit does not round the difference to float
double cells(float p, float origin, float scale) {
    return (static_cast<double>(p) - origin) * scale;
}

}  // namespace

// 0x00414920 Grid::GetHeight
float Grid::height_at(long index) const {
    if (index < 0 || static_cast<std::size_t>(index) >= g_.heights.size()) return g_.base_height;
    return g_.height_at(static_cast<std::size_t>(index));
}

// 0x00414950 Grid::IsOutside
bool Grid::is_outside(const Vec3& p) const {
    return !is_inside(p);
}

// 0x00414ca0 Grid::IsInside
bool Grid::is_inside(const Vec3& p) const {
    const int x = static_cast<int>(cells(p.x, g_.origin_x, g_.scale));
    const int y = static_cast<int>(cells(p.y, g_.origin_y, g_.scale));
    return x >= 0 && x < g_.width - 1 && y >= 0 && y < g_.height - 1;
}

// 0x004149b0 Grid::GetHeight
float Grid::get_height(const Vec3& p) const {
    float x = to_float(cells(p.x, g_.origin_x, g_.scale));
    float y = to_float(cells(p.y, g_.origin_y, g_.scale));
    const int cell_x = static_cast<int>(x);
    const int cell_y = static_cast<int>(y);
    x -= static_cast<float>(cell_x);
    const long index = (static_cast<long>(cell_y) << g_.shift) + cell_x;
    y -= static_cast<float>(cell_y);
    const double h0 = height_at(index);
    const double h1 = height_at(index + 1);
    const double h2 = height_at(index + g_.width);
    const double h3 = height_at(index + 1 + g_.width);
    const double rest_y = 1.0f - y;
    const double rest_x = 1.0f - x;
    const double near = rest_y * h0 + h2 * y;
    const double far = rest_y * h1 + h3 * y;
    return to_float(rest_x * near + far * x);
}

// 0x00414aa0 Grid::GetNormal
void Grid::get_normal(const Vec3& p, Vec3& normal) const {
    Vec3 a{p.x, p.y - 1.0f, 0.0f};
    Vec3 b{p.x - 1.0f, p.y + 1.0f, 0.0f};
    Vec3 c{p.x + 1.0f, p.y + 1.0f, 0.0f};
    a.z = get_height(a);
    b.z = get_height(b);
    c.z = get_height(c);
    const Vec3 v{c.x - a.x, c.y - a.y, c.z - a.z};
    const Vec3 u{b.x - a.x, b.y - a.y, b.z - a.z};
    const double x = static_cast<double>(u.z) * v.y - static_cast<double>(u.y) * v.z;
    const double y = static_cast<double>(v.z) * u.x - static_cast<double>(u.z) * v.x;
    const double z = static_cast<double>(u.y) * v.x - static_cast<double>(v.y) * u.x;
    const float fx = to_float(x);
    const float fy = to_float(y);
    const float fz = to_float(z);
    const float factor =
        1.0f /
        to_float(std::sqrt(static_cast<double>(fz) * fz + static_cast<double>(fy) * fy + static_cast<double>(fx) * fx));
    normal.x = fx * factor;
    normal.y = fy * factor;
    normal.z = fz * factor;
}

// 0x00414bf0 Grid::GetType
int Grid::get_type(const Vec3& p) const {
    const long index = get_index(p);
    if (index < 0 || static_cast<std::size_t>(index) >= g_.types.size()) return 0;
    return g_.types[static_cast<std::size_t>(index)];
}

// 0x00414c10 Grid::GetIndex
long Grid::get_index(const Vec3& p) const {
    const int x = static_cast<int>(cells(p.x, g_.origin_x, g_.scale));
    const int y = static_cast<int>(cells(p.y, g_.origin_y, g_.scale));
    return (static_cast<long>(y) << g_.shift) + x;
}

// 0x00414c50 Grid::GetCell
Cell Grid::get_cell(const Vec3& p) const {
    return Cell{static_cast<int>(std::floor(cells(p.x, g_.origin_x, g_.scale))),
                static_cast<int>(std::floor(cells(p.y, g_.origin_y, g_.scale)))};
}

int Grid::type_at(int x, int y) const {
    const long index = (static_cast<long>(y) << g_.shift) + x;
    if (index < 0 || static_cast<std::size_t>(index) >= g_.types.size()) return 0;
    return g_.types[static_cast<std::size_t>(index)];
}

float Grid::height_at_cell(int x, int y) const {
    return height_at((static_cast<long>(y) << g_.shift) + x);
}

}  // namespace funk::sim
