// How a vehicle runs into walls and steps (src/sim/collision.cpp). Other vehicles are not part of this port: the
// computer vehicles it runs with do not touch each other in the recorded runs it is compared with.
#include <cmath>

#include "sim/race_sim.h"

namespace funk::sim {

namespace {

inline double D(float v) {
    return v;
}
inline float F(double v) {
    return static_cast<float>(v);
}

// a surface of the grid that no vehicle gets through
inline bool is_wall(const Route& route, int type) {
    return type < 0x100 && type >= 0 && !route.surfaces[static_cast<std::size_t>(type)];
}

// into 0 to 1
inline void limit_part(float& part) {
    if (part >= 1.0f) {
        part = 1.0f;
    } else if (part <= 0.0f) {
        part = 0.0f;
    }
}

inline float magnitude2(const Vec2& v) {
    return F(std::sqrt(static_cast<double>(v.x) * v.x + static_cast<double>(v.y) * v.y));
}

inline void set_length(Vec2& v, float length) {
    const float current = magnitude2(v);
    if (current > 0.0f) {
        const float factor = F(D(length) / current);
        v.x *= factor;
        v.y *= factor;
    }
}

// the same as the original: the lower end is compared with <=
inline float bounded(float value, float min, float max) {
    return value >= max ? max : (value <= min ? min : value);
}

inline float within(float value, float min, float max) {
    return value >= max ? max : (value > min ? value : min);
}

}  // namespace

// 0x00410cc0
bool Vehicle::check_walls(const Vec3& where, Vec2* normal) const {
    const Grid& grid = sim->grid;
    const CarType& car = *car_type;
    bool hit = false;

    Cell cell = grid.get_cell(where);
    cell.x -= car.mask_size / 2;
    cell.y -= car.mask_size / 2;
    const std::uint8_t* mask = car.mask.data();
    const int size = car.mask_size;
    for (int y = 0; size > y; y++) {
        for (int x = 0; x < size; x++) {
            if (*mask++ && is_wall(sim->route, grid.type_at(x + cell.x, y + cell.y))) hit = true;
        }
    }

    if (hit && normal) get_wall_normal(where, normal);
    return hit;
}

// 0x00410dd0
bool Vehicle::check_steps(const Vec3& where, Vec2* normal) const {
    if ((unk0xc4 & 4) == 4) return false;

    const Grid& grid = sim->grid;
    const CarType& car = *car_type;
    bool hit = false;

    Cell cell = grid.get_cell(where);
    cell.x -= car.mask_size / 2;
    cell.y -= car.mask_size / 2;
    const std::uint8_t* mask = car.mask.data();
    const float ground = grid.get_height(where);
    float highest = grid.get_height(where);

    for (int y = 0; y < car.mask_size; y++) {
        for (int x = 0; x < car.mask_size; x++) {
            if (*mask++) {
                const float height = grid.height_at_cell(x + cell.x, y + cell.y);
                if (height > highest) highest = height;
            }
        }
    }

    if (highest - ground > sim->max_step_height) {
        if (normal) {
            const Vec2 direction = *normal;
            get_step_normal(where, normal);
            if (F(D(direction.x) * normal->x + D(direction.y) * normal->y) < 0.0f) hit = true;
        } else {
            hit = true;
        }
    }
    return hit;
}

// 0x00410f50
void Vehicle::get_wall_normal(const Vec3& where, Vec2* normal) const {
    const Grid& grid = sim->grid;
    const CarType& car = *car_type;
    Vec2 center{};
    int count = 0;

    Cell cell = grid.get_cell(where);
    cell.x -= car.mask_size / 2;
    cell.y -= car.mask_size / 2;
    const std::uint8_t* mask = car.mask.data();

    for (int y = 0; y < car.mask_size; y++) {
        for (int x = 0; x < car.mask_size; x++) {
            if (*mask++) {
                const Cell tile{x + cell.x, y + cell.y};
                if (is_wall(sim->route, grid.type_at(tile.x, tile.y))) {
                    center.x += static_cast<float>(tile.x);
                    center.y += static_cast<float>(tile.y);
                    count++;
                }
            }
        }
    }

    if (count) {
        center.x = F(D(center.x) / count);
        center.y = F(D(center.y) / count);
        center.x += 0.5f;
        center.y += 0.5f;
        Cell start{static_cast<int>(center.x), static_cast<int>(center.y)};
        start.x -= car.mask_size / 2;
        start.y -= car.mask_size / 2;
        const Cell here = grid.get_cell(where);

        float away_x = 0.0f;
        float away_y = 0.0f;
        mask = car.mask.data();

        for (int row = 0; row < car.mask_size; row++) {
            for (int column = 0; column < car.mask_size; column++) {
                if (*mask++) {
                    if (column + start.x >= 0 && column + start.x < grid.width() && row + start.y >= 0 &&
                        row + start.y < grid.height() &&
                        is_wall(sim->route, grid.type_at(column + start.x, row + start.y))) {
                        const int dx = here.x - column - start.x;
                        const int dy = here.y - row - start.y;
                        const int square = dx * dx + dy * dy;
                        if (square) {
                            away_x = F(D(away_x) + D(static_cast<float>(dx)) / square);
                            away_y = F(D(away_y) + D(static_cast<float>(dy)) / square);
                        }
                    }
                }
            }
        }

        normal->x = away_x;
        normal->y = away_y;
        set_length(*normal, 1.0f);
    } else {
        normal->x = 1.0f;
        normal->y = 0.0f;
    }
}

// 0x00411270
void Vehicle::get_step_normal(const Vec3& where, Vec2* normal) const {
    const Grid& grid = sim->grid;
    const CarType& car = *car_type;
    Vec2 center{};
    int count = 0;

    Cell cell = grid.get_cell(where);
    cell.x -= car.mask_size / 2;
    cell.y -= car.mask_size / 2;
    const float ground = grid.get_height(where);
    const std::uint8_t* mask = car.mask.data();

    for (int y = 0; y < car.mask_size; y++) {
        for (int x = 0; x < car.mask_size; x++) {
            if (*mask++) {
                const Cell tile{x + cell.x, y + cell.y};
                if (grid.height_at_cell(tile.x, tile.y) - ground > sim->max_step_height) {
                    center.x += static_cast<float>(tile.x);
                    center.y += static_cast<float>(tile.y);
                    count++;
                }
            }
        }
    }

    if (count) {
        center.x = F(D(center.x) / count);
        center.y = F(D(center.y) / count);
        center.x += 0.5f;
        center.y += 0.5f;
        Cell start{static_cast<int>(center.x), static_cast<int>(center.y)};
        const Cell here = grid.get_cell(where);

        float away_x = 0.0f;
        float away_y = 0.0f;

        start.x -= car.mask_size / 2;
        start.y -= car.mask_size / 2;
        mask = car.mask.data();

        for (int row = 0; row < car.mask_size; row++) {
            for (int column = 0; column < car.mask_size; column++) {
                if (*mask++) {
                    if (column + start.x >= 0 && column + start.x < grid.width() && row + start.y >= 0 &&
                        row + start.y < grid.height() &&
                        grid.height_at_cell(column + start.x, row + start.y) - ground > sim->max_step_height) {
                        const int dx = here.x - column - start.x;
                        const int dy = here.y - row - start.y;
                        const int square = dx * dx + dy * dy;
                        if (square) {
                            away_x = F(D(away_x) + D(static_cast<float>(dx)) / square);
                            away_y = F(D(away_y) + D(static_cast<float>(dy)) / square);
                        }
                    }
                }
            }
        }

        normal->x = away_x;
        normal->y = away_y;
        set_length(*normal, 1.0f);
    } else {
        normal->x = 1.0f;
        normal->y = 0.0f;
    }
}

// 0x004108a0: moves back to where it was and then on in steps of half a cell until a wall or a step is in the way
bool Vehicle::sweep_walls(const Vec3& before) {
    const Vec3 target = position;
    position = before;

    const float distance_to_go = distance(before, target);
    float step = sim->grid.scale() * 0.5f;
    if (step < distance_to_go) {
        step = F(D(step) / distance_to_go);
    } else {
        step = 1.0f;
    }

    float part = 0.0f;
    do {
        part += step;
        limit_part(part);

        Vec3 point;
        point.x = target.x - before.x;
        point.y = target.y - before.y;
        point.z = target.z - before.z;
        scale_axes(point, part);
        add(point, before);

        Vec2& normal = wall_normal;
        normal.x = velocity.x;
        normal.y = velocity.y;

        if (!check_walls(point, &normal)) {
            if (check_steps(point, &normal)) return true;
            position = point;
            continue;
        }

        wall_frames = 8;
        unk0xc4 |= 2;
        wall_speed = -F(D(velocity.x) * normal.x + D(velocity.y) * normal.y);

        const float top_speed = F(D(car_type->motor_top_speed[levels[2]]) * car_type->speed * sim->route.frame_time);
        wall_speed = bounded(wall_speed, F(D(top_speed) * 0.1f), top_speed);
        return true;
    } while (part < 1.0f);

    return false;
}

// 0x004115a0: for a computer vehicle the car is tilted away from the wall, the body of a human one is steered
void Vehicle::bounce_off_wall(const Vec2& normal) {
    const Route& route = sim->route;
    const CarType& car = *car_type;
    const float impact = -F(D(velocity.x) * normal.x + D(velocity.y) * normal.y);

    if (impact > 0.0f) {
        Vec3 change;
        Vec3 away{-normal.x, -normal.y, 0.0f};
        const float y = away.y;
        const double factor = (D(car.wall_collide_cor) + 1.0f) * impact;
        const float x = F(away.x * factor);
        change.x = x;
        change.y = F(factor * y);
        change.z = F(away.z * factor);
        subtract(velocity, change);
        // the bump sound is only for a human player

        const Vec3 back{-change.x, -change.y, -change.z};
        Matrix3 swapped = matrix;
        swap_axes(swapped);
        Vec3 roll = apply_matrix(back, swapped);

        const float top_speed = F(D(car.motor_top_speed[levels[2]]) * car.speed * route.frame_time);
        roll.x /= top_speed;
        roll.y /= top_speed;
        roll.z /= top_speed;

        forward_axis.x = -roll.y;
        forward_axis.y = -roll.x;

        if (magnitude2(forward_axis) > 1.0f) {
            const float f = F(1.0 / D(magnitude2(forward_axis)));
            forward_axis.x *= f;
            forward_axis.y *= f;
        }

        spin.x = F(D(spin.x) + D(car.wall_collide_x_roll) * route.frame_time * roll.y * 3.141592653589793);
        spin.y = F(D(spin.y) + D(car.wall_collide_y_roll) * route.frame_time * roll.x * 3.141592653589793);

        const float shift = load.y - within(load.y, -0.5f, 0.5f);

        if (shift != 0.0f) {
            double turn = load.x;
            turn *= route.frame_time;
            turn *= shift * 6.283185307179586;
            rotate(F(-(turn + turn)));
        } else {
            // computer vehicles are tilted away from the wall (the branch of the human one is left out)
            tilt(normal, F(std::fabs(D(load.x)) * route.frame_time * 10.0));
        }
    }
}

// 0x00411990: from the wall to the nearest free place
void Vehicle::push_out_of_wall() {
    if (--wall_frames <= 0) unk0xc4 &= ~2;

    Vec2 push = wall_normal;
    push.x *= wall_speed;
    push.y *= wall_speed;

    const auto length_of = [](const Vec2& v) {
        const double y = v.y;
        return F(std::sqrt(y * y + static_cast<double>(v.x) * v.x));
    };

    if (length_of(push) < sim->grid.scale()) {
        push = wall_normal;
        const float len = length_of(push);
        if (len > 0.0f) {
            const float f = F(D(sim->grid.scale()) / len);
            push.x *= f;
            push.y *= f;
        }
    }

    // from here on the place the vehicle wants to get to
    push.x += position.x;
    push.y += position.y;
    float nearest = 9999.0f;
    Vec2 best{position.x, position.y};

    for (int i = 0; i < 8; i++) {
        const double angle = i * 0.7853981633974483;
        Vec2 point{F(std::cos(angle)), F(std::sin(angle))};
        point.x = F(D(point.x) * wall_speed);
        point.y = F(D(point.y) * wall_speed);
        point.x += position.x;
        point.y += position.y;

        if (!check_walls(Vec3{point.x, point.y, 0.0f}, nullptr)) {
            const float y = push.y - point.y;
            const float x = push.x - point.x;
            const float dist = F(std::sqrt(static_cast<double>(x) * x + static_cast<double>(y) * y));
            if (dist < nearest) {
                best = point;
                nearest = dist;
            }
        }
    }

    position.x = best.x;
    position.y = best.y;
    wall_speed *= 0.75f;
}

// 0x00410830
void Vehicle::collide(const Vec3& before) {
    if (sweep_walls(before)) bounce_off_wall(wall_normal);
    if ((unk0xc4 & 2) == 2) push_out_of_wall();
    // other vehicles: not part of this port
}

}  // namespace funk::sim
