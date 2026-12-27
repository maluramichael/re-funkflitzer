// How a vehicle runs into walls, steps and other vehicles (src/sim/collision.cpp).
#include <cmath>

#include "sim/race_sim.h"
#include "sim/x87.h"

namespace funk::sim {

namespace {

constexpr float kSmallestStep = 1.0f / 256;  // of the way of a frame, in sweep_walls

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
        // machine code: x stays in the register, y is rounded to float twice; __ftol rounds to the nearest
        Cell start{x87::ftol(D(center.x) / count + 0.5f), x87::ftol(F(D(F(D(center.y) / count)) + 0.5f))};
        start.x -= car.mask_size / 2;
        start.y -= car.mask_size / 2;
        const Cell here = grid.get_cell(where);

        double away_x = 0.0;
        double away_y = 0.0;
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
                            away_x += static_cast<double>(dx) / square;
                            away_y += static_cast<double>(dy) / square;
                        }
                    }
                }
            }
        }

        // machine code: both sums stay in the register; x is scaled from it, y from its float
        normal->x = F(away_x);
        normal->y = F(away_y);
        const double length = std::sqrt(away_y * away_y + away_x * away_x);
        if (length > 0.0f) {
            const float factor = F(1.0f / length);
            normal->x = F(D(factor) * away_x);
            normal->y = F(D(factor) * normal->y);
        }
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
                if (grid.height_at_cell_exact(tile.x, tile.y) - ground > sim->max_step_height) {
                    center.x += static_cast<float>(tile.x);
                    center.y += static_cast<float>(tile.y);
                    count++;
                }
            }
        }
    }

    if (count) {
        // machine code: y stays in the register, x is rounded to float twice; __ftol rounds to the nearest
        Cell start{x87::ftol(F(D(F(D(center.x) / count)) + 0.5f)), x87::ftol(D(center.y) / count + 0.5f)};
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
                        grid.height_at_cell_exact(column + start.x, row + start.y) - ground > sim->max_step_height) {
                        const int dx = here.x - column - start.x;
                        const int dy = here.y - row - start.y;
                        const int square = dx * dx + dy * dy;
                        if (square) {
                            away_x = F(D(away_x) + static_cast<double>(dx) / square);
                            away_y = F(D(away_y) + static_cast<double>(dy) / square);
                        }
                    }
                }
            }
        }

        // machine code: the length and its inverse stay in the register
        normal->x = away_x;
        normal->y = away_y;
        const double length = std::sqrt(D(away_y) * away_y + D(away_x) * away_x);
        if (length > 0.0f) {
            const double factor = 1.0f / length;
            normal->x = F(factor * away_x);
            normal->y = F(factor * away_y);
        }
    } else {
        normal->x = 1.0f;
        normal->y = 0.0f;
    }
}

// 0x004108a0: moves back to where it was and then on in steps of half a cell until a wall or a step is in the way.
// Written after the machine code: the distance stays in the register, (x x + y y) + z z, and so does x of the point.
bool Vehicle::sweep_walls(const Vec3& before) {
    const Vec3 target = position;
    position = before;

    const double gone_x = D(target.x) - before.x;
    const double gone_y = D(target.y) - before.y;
    const double gone_z = D(target.z) - before.z;
    const double distance_to_go = std::sqrt((gone_x * gone_x + gone_y * gone_y) + gone_z * gone_z);
    const double half_cell = D(sim->grid.scale()) * 0.5f;
    float step = 1.0f;
    if (half_cell < distance_to_go) step = F(half_cell / distance_to_go);
    // No car goes 128 cells in a frame. A broken track can throw one so far that the original would step for minutes,
    // or for ever once the step is lost in the float.
    if (step < kSmallestStep) step = kSmallestStep;

    float part = 0.0f;
    do {
        part += step;
        limit_part(part);

        Vec3 point;
        point.x = F((D(target.x) - before.x) * part + before.x);
        point.y = F(D(F(D(F(D(target.y) - before.y)) * part)) + before.y);
        point.z = F(D(F(D(F(D(target.z) - before.z)) * part)) + before.z);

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
    // machine code: the impact, the factor, the top speed and the length stay in the register
    const double impact = -(D(velocity.y) * normal.y + D(velocity.x) * normal.x);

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
        // 0x00412320 PlayBumpSound: the sound of a bump is for a human player, one of three at random; the limit is a
        // fifth of the top speed per step (an extended register, the impact is the float it was rounded to). The
        // random number is drawn as in the original; which of the three sounds plays, the frame decides.
        if (is_human() &&
            D(F(std::fabs(impact))) > D(car.motor_top_speed[levels[2]]) * car.speed * route.frame_time * 0.2) {
            sim->random.step();
            static constexpr int kBumpSounds[3] = {0xbdf, 0xbe0, 0xbe1};
            sim->sound.start_at(kBumpSounds[sim->frames % 3], position.x, position.y, position.z);
        }

        const Vec3 back{-change.x, -change.y, -change.z};
        Matrix3 swapped = matrix;
        swap_axes(swapped);
        Vec3 roll = apply_matrix(back, swapped);

        const double top_speed = D(car.motor_top_speed[levels[2]]) * car.speed * route.frame_time;
        roll = Vec3{F(roll.x / top_speed), F(roll.y / top_speed), F(roll.z / top_speed)};

        forward_axis.x = -roll.y;
        forward_axis.y = -roll.x;

        const double axis_length = std::sqrt(D(forward_axis.x) * forward_axis.x + D(forward_axis.y) * forward_axis.y);
        if (axis_length > 1.0f) {
            const double f = 1.0f / axis_length;
            forward_axis.x = F(f * forward_axis.x);
            forward_axis.y = F(f * forward_axis.y);
        }

        spin.x = F(D(spin.x) + D(car.wall_collide_x_roll) * route.frame_time * roll.y * 3.141592653589793);
        spin.y = F(D(spin.y) + D(car.wall_collide_y_roll) * route.frame_time * roll.x * 3.141592653589793);

        const double shift = D(load.y) - within(load.y, -0.5f, 0.5f);

        if (shift != 0.0f) {
            const double turn = D(load.x) * route.frame_time * shift * 6.283185307179586;
            rotate(F(-(turn + turn)));
        } else if (is_computer() || unk0x0c) {
            tilt(normal, F(std::fabs(D(load.x)) * route.frame_time * 10.0));
        } else {
            // an easy human vehicle is turned towards the next waypoint, or away from the wall when the way there is
            // blocked. Machine code: x and, on the free way, z of the heading stay in the register.
            const std::size_t point = static_cast<std::size_t>(waypoint) % route.points.size();
            const Vec3 target = sim->track_model.parts[static_cast<std::size_t>(route.points[point])].pivot;
            double head_x;
            float head_y;
            double head_z;
            if (is_way_blocked(position, target)) {
                head_x = normal.x;
                head_y = normal.y;
                head_z = 0.0;
            } else {
                head_x = D(target.x) - position.x;
                head_y = F(D(target.y) - position.y);
                head_z = D(target.z) - position.z;
            }
            const double length = std::sqrt((D(head_y) * head_y + head_z * head_z) + head_x * head_x);
            if (length > 0.0f) {
                const float inverse = F(1.0f / length);
                const Vec2 heading{F(D(inverse) * head_x), F(D(inverse) * head_y)};
                tilt(heading, F(std::fabs(D(load.x)) * route.frame_time * 16.0));
            }
        }
    }
}

// 0x004106d0 IsWayBlocked: steps of half a grid cell from `from` to `to`, true if one is in a wall or on a step
bool Vehicle::is_way_blocked(const Vec3& from, const Vec3& to) const {
    bool blocked = false;
    const double dz = D(to.z) - from.z;
    const double dy = D(to.y) - from.y;
    const double dx = D(to.x) - from.x;
    const double distance = std::sqrt((dx * dx + dy * dy) + dz * dz);
    const float half = F(D(sim->grid.scale()) * 0.5f);
    const float step = half < distance ? F(D(half) / distance) : 1.0f;

    float part = 0.0f;
    do {
        part = F(D(part) + step);
        if (part >= 1.0f) {
            part = 1.0f;
        } else if (part <= 0.0f) {
            part = 0.0f;
        }
        // machine code: x of the difference stays in the register
        const Vec3 point{F((D(to.x) - from.x) * part + from.x), F(D(F(D(F(D(to.y) - from.y)) * part)) + from.y),
                         F(D(F(D(F(D(to.z) - from.z)) * part)) + from.z)};
        if (check_walls(point, nullptr) || check_steps(point, nullptr)) blocked = true;
    } while (part < 1.0f);
    return blocked;
}

// 0x00411990 PushOutOfWall: of eight places around the vehicle the free one nearest to where the wall pushes it.
// Written after the machine code: x of the push, the sine of a direction times the speed and the distances stay in the
// register, the cosine and y of the push are stored.
void Vehicle::push_out_of_wall() {
    if (--wall_frames <= 0) unk0xc4 &= ~2;

    const double scale = sim->grid.scale();
    double push_x = D(wall_normal.x) * wall_speed;
    const double push_y_held = D(wall_normal.y) * wall_speed;
    float push_y = F(push_y_held);
    if (std::sqrt(push_x * push_x + push_y_held * push_y_held) < scale) {
        push_x = wall_normal.x;
        push_y = wall_normal.y;
        const double length = std::sqrt(D(wall_normal.x) * wall_normal.x + D(wall_normal.y) * wall_normal.y);
        if (length > 0.0) {
            const double f = scale / length;
            push_x = D(wall_normal.x) * f;
            push_y = F(D(wall_normal.y) * f);
        }
    }

    // from here on the place the vehicle wants to get to
    const float target_x = F(push_x + position.x);
    const float target_y = F(D(push_y) + position.y);
    float nearest = 9999.0f;
    Vec2 best{position.x, position.y};

    for (int i = 0; i < 8; i++) {
        const double angle = i * 0.7853981633974483;
        Vec2 point;
        point.x = F(D(x87::cos_of(angle)) * wall_speed);
        point.x = F(D(point.x) + position.x);
        point.y = F(x87::times_sin(angle, wall_speed) + position.y);

        if (!check_walls(Vec3{point.x, point.y, 0.0f}, nullptr)) {
            const double y = D(target_y) - point.y;
            const double x = D(target_x) - point.x;
            const double dist = std::sqrt(x * x + y * y);
            if (dist < nearest) {
                best = point;
                nearest = F(dist);
            }
        }
    }

    position.x = best.x;
    position.y = best.y;
    wall_speed = F(D(wall_speed) * 0.75f);
}

// 0x00410830
void Vehicle::collide(const Vec3& before) {
    if (sweep_walls(before)) bounce_off_wall(wall_normal);
    if ((unk0xc4 & 2) == 2) push_out_of_wall();
    if (Vehicle* other = find_overlap(position)) bounce_off_vehicle(before, *other);
}

// 0x00410b00 FindOverlap: the first vehicle after this one that is closer than both radii; the meeting point goes to
// overlap_position. Written after the machine code: the distance and the sum of the radii stay in the register.
Vehicle* Vehicle::find_overlap(const Vec3& at) {
    const int flags = unk0x134;  // GetData()->GetVehicle() is this vehicle
    for (std::size_t i = static_cast<std::size_t>(index) + 1; i < sim->vehicles.size(); i++) {
        Vehicle& other = sim->vehicles[i];
        if ((flags & 0x20) == 0x20 || (other.unk0x134 & 0x20) == 0x20 || (flags & 2) == 2 || (other.unk0x134 & 2) == 2)
            continue;
        const float own_radius = car_type->unk0x1ac;
        const float other_radius = other.car_type->unk0x1ac;
        const double dz = D(other.position.z) - at.z;
        const double dy = D(other.position.y) - at.y;
        const double dx = D(other.position.x) - at.x;
        const double distance = std::sqrt((dx * dx + dy * dy) + dz * dz);
        const double reach = D(other_radius) + own_radius;
        if (!(reach > distance)) continue;

        overlap_position =
            Vec3{F(D(at.x) - other.position.x), F(D(at.y) - other.position.y), F(D(at.z) - other.position.z)};
        const double share = own_radius / reach;
        overlap_position =
            Vec3{F(share * overlap_position.x), F(share * overlap_position.y), F(share * overlap_position.z)};
        overlap_position =
            Vec3{F(D(other.position.x) + overlap_position.x), F(D(other.position.y) + overlap_position.y),
                 F(D(other.position.z) + overlap_position.z)};
        return &other;
    }
    return nullptr;
}

// 0x00411b40 BounceOffVehicle: the parts of both velocities along the line between the two are exchanged like a
// collision of two masses, the rest stays; what changed tilts both. Written after the machine code.
void Vehicle::bounce_off_vehicle(const Vec3& before, Vehicle& other) {
    const Route& route = sim->route;
    Vec3 direction{F(D(other.position.x) - before.x), F(D(other.position.y) - before.y),
                   F(D(other.position.z) - before.z)};
    const auto norm = [](const Vec3& v) { return std::sqrt((D(v.y) * v.y + D(v.z) * v.z) + D(v.x) * v.x); };
    if (norm(direction) == 0.0) {
        direction = Vec3{F(D(other.position.x) - position.x), F(D(other.position.y) - position.y),
                         F(D(other.position.z) - position.z)};
    }
    if (norm(direction) == 0.0) {
        direction = Vec3{F(D(velocity.x) - other.velocity.x), F(D(velocity.y) - other.velocity.y),
                         F(D(velocity.z) - other.velocity.z)};
    }
    // Vector3::Length (0x00412390): (x x + y y) + z z, returned in the register
    const double length =
        std::sqrt(D(direction.x) * direction.x + D(direction.y) * direction.y + D(direction.z) * direction.z);
    const float factor = F(1.0f / length);
    direction = Vec3{F(D(factor) * direction.x), F(D(factor) * direction.y), F(D(factor) * direction.z)};

    // Dot: (z z + y y) + x x
    const auto along_of = [&](const Vec3& v) {
        return D(direction.z) * v.z + D(direction.y) * v.y + D(direction.x) * v.x;
    };
    const float closing = F(along_of(velocity) - along_of(other.velocity));

    const double mine = along_of(velocity);
    Vec3 along{F(D(direction.x) * mine), F(D(direction.y) * mine), F(D(direction.z) * mine)};
    Vec3 rest{F(D(velocity.x) - along.x), F(D(velocity.y) - along.y), F(D(velocity.z) - along.z)};
    const double theirs = along_of(other.velocity);
    Vec3 other_along{F(D(direction.x) * theirs), F(D(direction.y) * theirs), F(D(direction.z) * theirs)};
    Vec3 other_rest{F(D(other.velocity.x) - other_along.x), F(D(other.velocity.y) - other_along.y),
                    F(D(other.velocity.z) - other_along.z)};

    if (!(closing > 0.0f)) return;

    // a human is involved: the bump of the bigger car type, heard where the vehicle is
    if (is_human() || other.is_human()) {
        const int bump = (type == 2 || other.type == 2) ? 0xbe3 : ((type == 1 || other.type == 1) ? 0xbe2 : 0xbe4);
        sim->sound.start_at(bump, position.x, position.y, position.z);
    }
    // a computer that a human hits stops thinking for a moment
    if (is_computer() && !other.is_computer()) {
        unk0x464 = 15;
        unk0x470 = 0.0f;
        unk0x474 = 0.0f;
    }
    if (!is_computer() && other.is_computer()) {
        other.unk0x464 = 15;
        other.unk0x470 = 0.0f;
        other.unk0x474 = 0.0f;
    }

    Vec3 change = along;
    const Vec3 other_change = other_along;
    along = Vec3{F(D(along.x) - other_along.x), F(D(along.y) - other_along.y), F(D(along.z) - other_along.z)};
    other_along = along;

    float mass = car_type->weight;
    float other_mass = other.car_type->weight;
    if (!is_computer()) mass = F(D(unk0x0c == 0 ? route.easy_human_mass_mult : route.human_mass_mult) * mass);
    if (!other.is_computer())
        other_mass = F(D(other.unk0x0c == 0 ? route.easy_human_mass_mult : route.human_mass_mult) * other_mass);
    const double bounce = D(other.car_type->vehicle_collide_cor) * car_type->vehicle_collide_cor;

    const double sum = D(other_mass) + mass;
    const double keep = (D(mass) - other_mass) * bounce / sum;
    along = Vec3{F(keep * along.x), F(D(along.y) * keep), F(D(along.z) * keep)};
    const double give = bounce * (D(mass) + mass) / sum;
    const double give_z = give * other_along.z;
    other_along.x = F(give * other_along.x);
    other_along.y = F(D(other_along.y) * give);
    along = Vec3{F(D(other_change.x) + along.x), F(D(other_change.y) + along.y), F(D(other_change.z) + along.z)};
    other_along =
        Vec3{F(D(other_change.x) + other_along.x), F(D(other_change.y) + other_along.y), F(D(other_change.z) + give_z)};
    velocity = Vec3{F(D(rest.x) + along.x), F(D(rest.y) + along.y), F(D(rest.z) + along.z)};
    other.velocity = Vec3{F(D(other_rest.x) + other_along.x), F(D(other_rest.y) + other_along.y),
                          F(D(other_rest.z) + other_along.z)};

    change = Vec3{-F(D(change.x) - along.x), -F(D(change.y) - along.y), -F(D(change.z) - along.z)};
    const Vec3 other_turn{-F(D(other_change.x) - other_along.x), -F(D(other_change.y) - other_along.y),
                          -F(D(other_change.z) - other_along.z)};

    const auto tilt_by = [&](Vehicle& v, const Vec3& push) {
        Matrix3 m = v.matrix;
        swap_axes(m);
        Vec3 roll = apply_matrix(push, m);
        const double top = D(v.car_type->motor_top_speed[v.levels[2]]) * v.car_type->speed * route.frame_time;
        roll = Vec3{F(D(roll.x) / top), F(D(roll.y) / top), F(D(roll.z) / top)};
        v.forward_axis.x = roll.y;
        v.forward_axis.y = -roll.x;
        v.spin.x = F(D(v.car_type->vehicle_collide_x_roll) * roll.y * route.frame_time * 3.141592653589793 + v.spin.x);
        v.spin.y = F(D(v.car_type->vehicle_collide_y_roll) * roll.x * route.frame_time * 3.141592653589793 + v.spin.y);
    };
    tilt_by(*this, change);
    tilt_by(other, other_turn);
}

}  // namespace funk::sim
