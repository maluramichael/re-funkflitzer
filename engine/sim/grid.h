#pragma once
// What the simulation asks of the track grid (Grid, src/sim/grid.h and grid.cpp) on top of the data of data/grid.h.
// The original reads its tables without any check; cells outside of them answer type 0 (a wall) and the base height
// here, the file is untrusted.
#include "data/grid.h"
#include "sim/vecmath.h"

namespace funk::sim {

class Grid {
public:
    explicit Grid(TrackGrid grid = {}) : g_(std::move(grid)) {}

    float scale() const { return g_.scale; }
    int shift() const { return g_.shift; }
    int width() const { return g_.width; }
    int height() const { return g_.height; }

    // 0x00414920 Grid::GetHeight(int)
    float height_at(std::int64_t index) const;
    double height_at_exact(std::int64_t index) const;  // the same before it is rounded to float (register value)
    // 0x00414950 Grid::IsOutside
    bool is_outside(const Vec3& p) const;
    // 0x004149b0 Grid::GetHeight: interpolated between the four corners around p
    float get_height(const Vec3& p) const;
    double get_height_exact(const Vec3& p) const;  // the same, as the register holds it before rounding
    // 0x00414aa0 Grid::GetNormal
    void get_normal(const Vec3& p, Vec3& normal) const;
    // 0x00414bf0 Grid::GetType
    int get_type(const Vec3& p) const;
    // 0x00414c10 Grid::GetIndex
    std::int64_t get_index(const Vec3& p) const;
    // 0x00414c50 Grid::GetCell
    Cell get_cell(const Vec3& p) const;
    // 0x00414ca0 Grid::IsInside
    bool is_inside(const Vec3& p) const;
    // the type of the cell at a row and column that may lie outside of the grid, like m_types[(y << m_shift) + x]
    int type_at(int x, int y) const;
    // the same for the height, like GetHeight((y << m_shift) + x)
    float height_at_cell(int x, int y) const;
    double height_at_cell_exact(int x, int y) const;

private:
    // (y << shift) + x in 32 bits like the original: a position far outside wraps around
    std::int64_t index_of(int x, int y) const {
        const std::uint32_t row = static_cast<std::uint32_t>(y) << g_.shift;
        return static_cast<std::int32_t>(row + static_cast<std::uint32_t>(x));
    }
    TrackGrid g_;
};

}  // namespace funk::sim
