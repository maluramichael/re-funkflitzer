// The physics of a vehicle (src/sim/physics.cpp). The original computes on the x87 unit at 53 bits and rounds when a
// value is stored in a float, so every chain of operations here runs in double and is rounded where the source stores
// into a float variable or member.
#include <cmath>

#include "sim/race_sim.h"
#include "sim/x87.h"

namespace funk::sim {

namespace {

constexpr double kPi = 3.14159265358979323846;

inline double D(float v) {
    return v;
}
inline float F(double v) {
    return static_cast<float>(v);
}

// to the length 1, the sum of the squares taken in the order of the original (z y x, y z x, x y z)
enum class Order { Zyx, Yzx, Xyz };

inline void normalize_in(Vec3& v, Order order) {
    const double x = v.x, y = v.y, z = v.z;
    double squared;
    switch (order) {
        case Order::Zyx:
            squared = z * z + y * y;
            squared += x * x;
            break;
        case Order::Yzx:
            squared = y * y + z * z;
            squared += x * x;
            break;
        default:
            squared = x * x + y * y;
            squared += z * z;
            break;
    }
    const float factor = F(1.0 / D(F(std::sqrt(squared))));
    v.x *= factor;
    v.y *= factor;
    v.z *= factor;
}

// Unit: the length in float, the reciprocal in float
inline void unit(Vec3& v) {
    const float factor = F(1.0 / D(length(v)));
    v.x *= factor;
    v.y *= factor;
    v.z *= factor;
}

inline Vec3 cross_plain(const Vec3& a, const Vec3& b) {
    return Vec3{F(D(a.y) * b.z - D(a.z) * b.y), F(D(a.z) * b.x - D(a.x) * b.z), F(D(a.x) * b.y - D(a.y) * b.x)};
}

// every product put into a float local first (CrossLocal)
inline Vec3 cross_local(const Vec3& a, const Vec3& b) {
    float x = F(D(a.y) * b.z);
    x = F(D(x) - D(a.z) * b.y);
    float y = F(D(a.z) * b.x);
    y = F(D(y) - D(a.x) * b.z);
    float z = F(D(a.x) * b.y);
    z = F(D(z) - D(a.y) * b.x);
    return Vec3{x, y, z};
}

inline Vec3 average(const Vec3& a, const Vec3& b) {
    return Vec3{F((D(a.x) + b.x) * 0.5f), F((D(a.y) + b.y) * 0.5f), F((D(a.z) + b.z) * 0.5f)};
}

inline Vec3 difference(const Vec3& a, const Vec3& b) {
    return Vec3{a.x - b.x, a.y - b.y, a.z - b.z};
}

inline void shift(Vec3& p, const Vec3& way) {
    p.x += way.x;
    p.y += way.y;
    p.z += way.z;
}

inline Vec3 scaled(const Vec3& v, float f) {
    return Vec3{F(D(v.x) * f), F(D(v.y) * f), F(D(v.z) * f)};
}

inline void turn(Vec3& v, const Matrix3& m) {
    v = apply_matrix(v, m);
}

inline float limit_to(float value, float min, float max) {
    return value >= max ? max : (value <= min ? min : value);
}

inline int limit_steps(int value, int min, int max) {
    return value >= max ? max : (value <= min ? min : value);
}

// how far p_value moves to the end of -1 to 1 that p_amount points to
inline float toward(float value, float amount) {
    return F((amount >= 0.0f ? (1.0 - D(value)) * amount : -((-1.0 - D(value)) * amount)) + value);
}

// between -limit and limit
inline float within(float value, float limit) {
    return value >= limit ? limit : (value <= -limit ? -limit : value);
}

inline float at_least(float value, float min) {
    return value < min ? min : value;
}

inline float size3(const Vec3& v) {
    return length(v);
}

// the length of the slip: y and z are summed first
inline float slip_size(const Vec3& v) {
    const double x = v.x, y = v.y, z = v.z;
    return F(std::sqrt((y * y + z * z) + x * x));
}

// gravity pulls less hard on the way up; the product stays in the register
inline float fall(float gravity, float speed) {
    return F((speed > 0.0f ? D(gravity) * 0.69f : D(gravity)) + speed);
}

// the middle of two corners over the ground
inline Vec2 middle(const Vec3& a, const Vec3& b) {
    Vec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.x *= 0.5f;
    r.y *= 0.5f;
    return r;
}

// Quaternion (src/math/quaternion.cpp), only Tumble uses it. Written after the machine code: doubles are values the
// original keeps in the FPU register.
struct Quat {
    float x = 0, y = 0, z = 0, w = 1;

    // 0x0044e530
    void from_matrix(const Matrix3& m) {
        static const int next[3] = {1, 2, 0};
        const double trace = (D(m[3]) + m[0]) + m[8];
        if (trace > 0.0f) {
            const double s = std::sqrt(trace + 1.0f);
            w = F(s * 0.5f);
            const double half = 0.5f / s;
            x = F((D(m[7]) - m[5]) * half);
            y = F((D(m[4]) - m[6]) * half);
            z = F((D(m[2]) - m[1]) * half);
        } else {
            const float a[3][3] = {{m[0], m[1], m[4]}, {m[2], m[3], m[5]}, {m[6], m[7], m[8]}};
            float q[4];
            int i = 0;
            if (a[1][1] > a[0][0]) i = 1;
            if (a[2][2] > a[i][i]) i = 2;
            const int j = next[i];
            const int k = next[j];
            double s = std::sqrt((D(a[i][i]) - (D(a[k][k]) + a[j][j])) + 1.0f);
            q[i] = F(s * 0.5f);
            if (s != 0.0f) s = 0.5f / s;
            q[3] = F((D(a[k][j]) - a[j][k]) * s);
            q[j] = F((D(a[i][j]) + a[j][i]) * s);
            q[k] = F((D(a[i][k]) + a[k][i]) * s);
            x = q[0];
            y = q[1];
            z = q[2];
            w = q[3];
        }
    }

    // 0x0044e6c0: xx, xy and zz stay in the register (products of two floats, exact in double)
    void to_matrix(Matrix3& m) const {
        if (std::fabs(x) < 1e-6 && std::fabs(y) < 1e-6 && std::fabs(z) < 1e-6) {
            set_identity(m);
            return;
        }
        const float x2 = x + x, y2 = y + y, z2 = z + z;
        const float wx = F(D(x2) * w), wy = F(D(y2) * w), wz = F(D(z2) * w);
        const double xx = D(x2) * x, xy = D(y2) * x;
        const float xz = F(D(z2) * x);
        const float yy = F(D(y2) * y), yz = F(D(z2) * y);
        const double zz = D(z2) * z;
        const float zz_f = F(zz);
        m[0] = F(1.0f - (zz + yy));
        m[1] = F(xy - wz);
        m[4] = F(D(xz) + wy);
        m[2] = F(xy + wz);
        m[3] = F(1.0f - (D(zz_f) + xx));
        m[5] = F(D(yz) - wx);
        m[6] = F(D(xz) - wy);
        m[7] = F(D(yz) + wx);
        m[8] = F(1.0f - (D(yy) + xx));
    }

    // 0x0044e800
    void slerp(const Quat& from, const Quat& to, float t) {
        double cosom = ((D(from.z) * to.z + D(from.y) * to.y) + D(to.w) * from.w) + D(from.x) * to.x;
        float sign = 1.0f;
        if (cosom < 0.0) {
            cosom = -cosom;
            sign = -1.0f;
        }
        double scale0, scale1;
        if (1.0 - cosom > 1e-5) {
            x87::slerp_scales(cosom, t, sign, &scale0, &scale1);
        } else {
            scale0 = 1.0 - t;
            scale1 = D(sign) * t;
        }
        x = F(D(from.x) * scale0 + D(to.x) * scale1);
        y = F(D(from.y) * scale0 + D(to.y) * scale1);
        z = F(D(from.z) * scale0 + D(to.z) * scale1);
        w = F(D(to.w) * scale1 + D(from.w) * scale0);
    }
};

}  // namespace

// 0x004231a0: the matrix from a direction, the side is the direction turned on the up axis. Written after the
// machine code: the lengths and x of the forward axis stay in the register.
void Vehicle::unk0x004231a0(const Vec3& offset) {
    const Vec3 d = offset;
    Vec3 side{F(0.0 - d.y), d.x, 0.0f};
    Vec3 up{F(D(side.z) * d.y - D(side.y) * d.z), F(D(d.z) * side.x - D(side.z) * d.x),
            F(D(side.y) * d.x - D(d.y) * side.x)};

    const double forward_inv = 1.0f / std::sqrt((D(d.z) * d.z + D(d.y) * d.y) + D(d.x) * d.x);
    const float forward_factor = F(forward_inv);
    const Vec3 forward{F(D(d.x) * forward_inv), F(D(d.y) * forward_factor), F(D(d.z) * forward_factor)};

    const double side_inv = 1.0f / std::sqrt((D(side.y) * side.y + D(side.z) * side.z) + D(side.x) * side.x);
    side = Vec3{F(side_inv * side.x), F(D(side.y) * side_inv), F(D(side.z) * side_inv)};
    const double up_inv = 1.0f / std::sqrt((D(up.y) * up.y + D(up.z) * up.z) + D(up.x) * up.x);
    up = Vec3{F(up_inv * up.x), F(D(up.y) * up_inv), F(D(up.z) * up_inv)};

    set_column(matrix, 0, forward);
    set_column(matrix, 1, side);
    set_column(matrix, 2, up);
}

// 0x00423120 Target::Unk0x00423120: puts the vehicle on the ground at a place and stops it
void Vehicle::unk0x00423120(const Vec3& where) {
    position = where;
    position.z = sim->grid.get_height(position);
    unk0xc4 &= ~0xf;
    load.x = 0.0f;
    load.y = 0.0f;
    unk0xd8 = 0.0f;
    velocity = Vec3{};
    spin = Vec3{};
    wheel_contact = 0;
    for (float& a : wheel_angle) a = 0.0f;
}

// 0x00423320
void Vehicle::touch_part(int part) {
    const TrackPart* p = sim->track_parts.get(part);
    if (p) {
        if (p->unk0x0c) unk0x104 = p->unk0x0c;
        if (p->unk0x10) unk0x108 = p->unk0x10;
    }
    sim->vehicles[static_cast<std::size_t>(index)].enter_part(part);
}

// 0x00423370 Vehicle::Spin: turned half a time around in a random direction, for `frames` steps
void Vehicle::spin_around(int frames) {
    if (sim->vehicles[static_cast<std::size_t>(index)].is_immune()) return;

    if (spin_time <= 0) {
        // RandomSign: the sign comes from the low bit
        const float amount = (sim->random.step() & 1) ? -6.2831855f : 6.2831855f;
        spin.z = F(D(spin.z) + D(sim->route.frame_time) * amount);
    }
    if (frames > spin_time) spin_time = frames;
}

// 0x004233f0 Vehicle::Sink
void Vehicle::sink(int frames) {
    if (!sim->vehicles[static_cast<std::size_t>(index)].is_immune() && frames > bubble_shock_time)
        bubble_shock_time = frames;
}

// 0x00423430 Vehicle::RedShock
void Vehicle::red_shock(int frames) {
    if (!sim->vehicles[static_cast<std::size_t>(index)].is_immune() && frames > red_shock_time) red_shock_time = frames;
}

// 0x00423470 Vehicle::Shock
void Vehicle::shock(int frames) {
    if (!sim->vehicles[static_cast<std::size_t>(index)].is_immune() && frames > shock_time) shock_time = frames;
}

// 0x004234b0
bool Vehicle::unk0x004234b0() {
    const Vec3 before = position;

    move();
    forward_axis.x *= 0.96f;
    forward_axis.y *= 0.96f;
    collide(before);
    unk0x104 = 0;
    unk0x108 = 0;

    if (spin_time > 0) spin_time--;
    if (bubble_shock_time > 0) bubble_shock_time--;
    if (red_shock_time > 0) red_shock_time--;
    if (shock_time > 0) shock_time--;

    ground();
    unk0x00427a70();

    speed_share = F(D(speed) / (D(car_type->motor_top_speed[levels[2]]) * car_type->speed * sim->route.frame_time));
    speed_share = limit_to(speed_share, 0.0f, 1.0f);
    return false;
}

// 0x004235e0: takes the measures of the car type and puts the vehicle on its start place
void Vehicle::setup() {
    car_type = &sim->car_types[static_cast<std::size_t>(type & 3)];
    const Model& model = sim->car_models[static_cast<std::size_t>(model_index)];

    wheel_parts[0] = find_part(model, "FL_Tire");
    wheel_parts[1] = find_part(model, "FR_Tire");
    wheel_parts[3] = find_part(model, "RL_Tire");
    wheel_parts[2] = find_part(model, "RR_Tire");
    steering_part = find_part(model, "antenna");

    const ModelPart& body = model.parts[0];
    const auto larger = [](float a, float b) { return a > b ? a : b; };
    const float ex = larger(-body.min.x, body.max.x);
    const float ey = larger(-body.min.y, body.max.y);
    const float ez = larger(-body.min.z, body.max.z);
    unk0xc4 = 0;
    spin_time = 0;
    bubble_shock_time = 0;
    red_shock_time = 0;
    shock_time = 0;
    radius = F(D(F(std::sqrt(D(ey) * ey + D(ez) * ez + D(ex) * ex))) + 0.1f);

    const std::size_t start = static_cast<std::size_t>(view_number & 3);
    unk0x00423120(sim->route.starts[start]);
    unk0x004231a0(sim->route.start_directions[start]);

    unk0x64 = Vec3{};
    side_force = 1.0f;
    forward_force = 1.0f;
    unk0xa0 = 0.0f;
    unk0xa4 = 0.0f;
    unk0xa8 = 0.5f;
    side_axis = Vec2{};
    forward_axis = Vec2{};
    speed_share = 0.0f;
    unk0xc0 = 0.0f;
}

// 0x00423b90: a wheel on the ground lifts the model a little when its random bit is set
void Vehicle::get_wheel_offset(int wheel_no, Vec3* offset) const {
    *offset = Vec3{};
    if ((wheel_contact & (1 << wheel_no)) == (1 << wheel_no) && unk0xf0[wheel_no]) {
        Vec3 up{matrix[4], matrix[5], matrix[8]};
        up = scaled(up, 0.25f);
        *offset = up;
    }
}

// 0x00423c20
void Vehicle::get_steering(Vec3* offset) const {
    offset->y = unk0xd8;
    offset->z = 0.7853982f;
    if (type == 2) offset->z = 0.3926991f;
    offset->z = F(D(load.y) * offset->z);
    offset->x = F(D(offset->z) * -0.5f);
}

// 0x00423c60
void Vehicle::get_corners(Vec3* corners) const {
    Matrix3 m = matrix;
    swap_axes(m);
    for (std::size_t i = 0; i < 4; i++) {
        Vec3 c = apply_matrix(car_type->corners[i], m);
        c.x = F(D(c.x) + position.x);
        c.y += position.y;
        c.z = F(D(c.z) + position.z);
        corners[i] = c;
    }
}

// 0x00423d00
bool Vehicle::is_moving() const {
    const float magnitude = length(velocity);
    return D(magnitude) > D(car_type->motor_top_speed[levels[2]]) * car_type->speed * sim->route.frame_time * 0.1f &&
           !(unk0xc4 & 0xc);
}

// 0x00423d60
void Vehicle::set_throttle(float t) {
    const float max = car_type->max_throttle_delta;
    if ((t > 0.0f) == (load.x > 0.0f)) {
        if (std::fabs(t) > std::fabs(load.x)) {
            const float delta = t - load.x;
            load.x += limit_to(delta, -max, max);
        } else {
            load.x = t;
        }
    } else {
        load.x = limit_to(t, -max, max);
    }
}

// 0x00423e90
void Vehicle::set_wheel(float w) {
    const float max = car_type->max_wheel_delta;
    if ((w > 0.0f) == (load.y > 0.0f)) {
        if (std::fabs(w) > std::fabs(load.y)) {
            const float delta = w - load.y;
            load.y += limit_to(delta, -max, max);
        } else {
            load.y = w;
        }
    } else {
        load.y = limit_to(w, -max, max);
    }
}

// 0x00424010: the matrix of the shadow, lying on the ground under the four corners
void Vehicle::get_matrix(Matrix3* out) const {
    Vec3 corners[4];
    get_corners(corners);
    for (Vec3& c : corners) c.z = sim->grid.get_height(c);

    const Vec3 front = average(corners[0], corners[1]);
    const Vec3 back = average(corners[3], corners[2]);
    Vec3 ahead = difference(front, back);
    Vec3 across = corners[0];
    subtract(across, corners[1]);
    Vec3 above = cross_plain(ahead, across);
    across = cross_plain(above, ahead);
    unit(ahead);
    unit(across);
    unit(above);
    set_column(*out, 0, ahead);
    set_column(*out, 1, across);
    set_column(*out, 2, above);
}

// 0x00424230. Written after the machine code: x of the push, z of the side and the inverse lengths of side and up
// stay in the register.
void Vehicle::tilt(const Vec2& direction, float amount) {
    Vec3 forward = get_column(matrix, 0);
    Vec3 up = get_column(matrix, 2);

    forward.x = F(D(forward.x) + D(direction.x) * amount);
    forward.y = F(D(forward.y) + F(D(direction.y) * amount));

    Vec3 side{F(D(up.y) * forward.z - D(up.z) * forward.y), F(D(up.z) * forward.x - D(up.x) * forward.z), 0.0f};
    const double side_z = D(up.x) * forward.y - D(up.y) * forward.x;
    side.z = F(side_z);
    up = Vec3{F(side_z * forward.y - D(side.y) * forward.z), F(D(forward.z) * side.x - D(side.z) * forward.x),
              F(D(side.y) * forward.x - D(side.x) * forward.y)};

    // Vector3::Length (0x00412390): (x x + y y) + z z
    const auto length_of = [](const Vec3& v) { return std::sqrt((D(v.x) * v.x + D(v.y) * v.y) + D(v.z) * v.z); };
    forward = scaled(forward, F(1.0f / length_of(forward)));
    const double side_inv = 1.0f / length_of(side);
    side = Vec3{F(side_inv * side.x), F(side_inv * side.y), F(D(side.z) * side_inv)};
    const double up_inv = 1.0f / length_of(up);
    up = Vec3{F(up_inv * up.x), F(D(up.y) * up_inv), F(D(up.z) * up_inv)};

    set_column(matrix, 0, forward);
    set_column(matrix, 1, side);
    set_column(matrix, 2, up);
}

// 0x004243d0
void Vehicle::rotate(float angle) {
    x87::rotate_z(angle, &matrix[0]);
}

// 0x00424450: the four wheels on the ground. Written after the machine code: the comments name the values the
// original keeps in the FPU register (53 bits) instead of rounding them to float.
void Vehicle::ground() {
    const Grid& grid = sim->grid;
    const Route& route = sim->route;
    Vec3 corners[4];
    get_corners(corners);

    int count = 0;
    float impact = 0.0f;
    float fall_strength = 0.0f;
    float bump = 0.0f;
    Vec3 sum{};
    Vec3 normal{};

    // a wheel on the ground: the corner is lifted onto it and counts for the mean
    const auto take_corner = [&](Vec3& corner, float height) {
        const double depth = D(height) - corner.z;
        if (depth > bump) bump = F(depth);
        sum.x = F(D(sum.x) + corner.x);
        count++;
        corner.z = height;
        sum.y = F(D(sum.y) + corner.y);
        sum.z = F(D(sum.z) + height);
    };

    for (int i = 0; i < 4; i++) {
        const std::size_t c = static_cast<std::size_t>(i);
        const float height = grid.get_height(corners[c]);

        if (!(wheel_contact & (1 << i))) {
            if (corners[c].z <= height) {
                wheel_contact |= 1 << i;
                take_corner(corners[c], height);

                // the cheats 0x200 and 0x400 (not in the engine) would halve and double the gravity here
                const double gravity = -D(route.unk0x10f0);
                const float shock =
                    F(D(route.frame_time) * gravity * car_type->shocks_shock[levels[1]] * car_type->shocks);

                grid.get_normal(corners[c], normal);

                // how fast the corner moves into the ground: the rise of the car from its spin, in the register
                const Vec3& corner = car_type->corners[c];
                const double rise = D(corner.y) * spin.x + velocity.z - D(corner.x) * spin.y;
                const double speed_down = -((D(velocity.x) * normal.x + D(normal.z) * rise) + D(velocity.y) * normal.y);
                if (speed_down > shock) {
                    const double force =
                        (speed_down - shock) * (D(car_type->shocks_cor[levels[1]]) * car_type->landing_cor);
                    if (impact < force) impact = F(force);
                }
                // the strength of the fall feeds the landing sound of a human player
                if (std::fabs(speed_down) > fall_strength) fall_strength = F(std::fabs(speed_down));
            }
        } else if (corners[c].z <= height) {
            take_corner(corners[c], height);
        } else {
            wheel_contact &= ~(1 << i);
        }

        touch_part(grid.get_type(corners[c]));
    }

    if (is_human() && fall_strength > 0.1f) {
        // g_landingSounds, 3045 to 3049, at the strength of the fall
        const int volume = x87::ftol(static_cast<double>(fall_strength) * 100.0);
        sim->sound.start(3045 + static_cast<int>(sim->random.step() % 5), false,
                         volume >= 100 ? 100 : (volume > 0 ? volume : 0));
    }

    if (count > 0) {
        const double number = count;
        sum.x = F(D(sum.x) / number);
        sum.y = F(D(sum.y) / number);
        sum.z = F(D(sum.z) / number);
    } else {
        sum = position;
    }

    grid.get_normal(sum, normal);

    if (impact > 0.0f) velocity.z = impact;

    Vec3 up = get_column(matrix, 2);
    const double dot_up = (D(normal.z) * up.z + D(up.x) * normal.x) + D(up.y) * normal.y;

    if (dot_up > 0.5f && (D(normal.z) * velocity.z + D(normal.y) * velocity.y) + D(normal.x) * velocity.x < 0.0f) {
        const bool left = (wheel_contact & 1) == 1 || (wheel_contact & 2) == 2;
        const bool right = (wheel_contact & 8) == 8 || (wheel_contact & 4) == 4;
        if (left && right) spin.y = 0.0f;
        const bool front = (wheel_contact & 1) == 1 || (wheel_contact & 8) == 8;
        const bool back = (wheel_contact & 2) == 2 || (wheel_contact & 4) == 4;
        if (front && back) spin.x = 0.0f;
    }

    if (count > 2) {
        const double planar = -(D(velocity.x) * normal.x + D(velocity.y) * normal.y);
        if (planar > velocity.z) velocity.z = F(planar);
    }

    if (dot_up > 0.0f) {
        const auto half = [](const Vec3& a, const Vec3& b) {
            return Vec3{F((D(a.x) + b.x) * 0.5f), F((D(a.y) + b.y) * 0.5f), F((D(a.z) + b.z) * 0.5f)};
        };
        const Vec3 front = half(corners[1], corners[0]);
        const Vec3 back = half(corners[2], corners[3]);

        // forward: x and z stay in the register, y and z are also stored
        const double fx = D(front.x) - back.x;
        float fy = F(D(front.y) - back.y);
        const double fz = D(front.z) - back.z;
        float fz_f = F(fz);
        const double sx = D(corners[0].x) - corners[1].x;
        const double sy = D(corners[0].y) - corners[1].y;
        const double sz = D(corners[0].z) - corners[1].z;
        up = Vec3{F(sz * fy - sy * fz), F(fz * sx - sz * fx), F(sy * fx - D(fy) * sx)};
        Vec3 side{F(fz * up.y - D(fy) * up.z), F(fx * up.z - fz * up.x), F(D(fy) * up.x - D(up.y) * fx)};

        const double forward_inv = 1.0f / std::sqrt((D(fy) * fy + fz * fz) + fx * fx);
        const float forward_factor = F(forward_inv);
        const float forward_x = F(fx * forward_inv);
        fy = F(D(fy) * forward_factor);
        fz_f = F(D(fz_f) * forward_factor);

        const double side_inv = 1.0f / std::sqrt((D(side.z) * side.z + D(side.y) * side.y) + D(side.x) * side.x);
        side = Vec3{F(side_inv * side.x), F(D(side.y) * side_inv), F(D(side.z) * side_inv)};
        const double up_inv = 1.0f / std::sqrt((D(up.x) * up.x + D(up.y) * up.y) + D(up.z) * up.z);
        up = Vec3{F(up_inv * up.x), F(D(up.y) * up_inv), F(up_inv * up.z)};

        set_column(matrix, 0, Vec3{forward_x, fy, fz_f});
        set_column(matrix, 1, side);
        set_column(matrix, 2, up);

        if (!(unk0xc4 & 0x10) && wheel_contact) {
            // the ground plane under the corners
            const double plane_inv = 1.0f / std::sqrt((D(up.x) * up.x + D(up.z) * up.z) + D(up.y) * up.y);
            const Vec3 plane_normal{F(plane_inv * up.x), F(D(up.y) * plane_inv), F(plane_inv * up.z)};
            const float plane_distance =
                F(-((D(plane_normal.x) * front.x + D(plane_normal.z) * front.z) + D(plane_normal.y) * front.y));

            const Vec3 point = position;
            if (plane_normal.z != 0.0f) {
                const double along =
                    (D(plane_normal.z) * point.z + D(plane_normal.y) * point.y) + D(point.x) * plane_normal.x;
                position.z = F(-(along + plane_distance) / plane_normal.z + point.z);
            }

            if ((position.z > corners[0].z && position.z > corners[1].z && position.z > corners[3].z &&
                 position.z > corners[2].z) ||
                (position.z < corners[0].z && position.z < corners[1].z && position.z < corners[3].z &&
                 position.z < corners[2].z)) {
                position = half(back, front);
            }
        }
    } else {
        position.z = F(D(bump) + position.z);
    }

    if ((unk0xc4 & 0x10) == 0x10) {
        unk0xc4 &= ~4;
        return;
    }

    if (wheel_contact) {
        unk0xc4 &= ~0x24;
        if ((D(normal.z) * up.z + D(up.x) * normal.x) + D(up.y) * normal.y > 0.0f || up.z > 0.69f) {
            unk0xc4 &= ~8;
        } else if (!(unk0xc4 & 8)) {
            unk0xc4 |= 8;
            flip_frame = static_cast<int>(sim->frames);
        }
    } else {
        if (!is_computer() && (unk0xc4 & 4) == 0) {
            spin = scaled(spin, 0.5f);
            if (!unk0x0c) unk0xc4 |= 0x20;
        }
        unk0xc4 |= 4;
    }
}

// 0x00424df0
void Vehicle::move() {
    if ((unk0xc4 & 4) == 4) {
        fly();
    } else if ((unk0xc4 & 8) == 8 || (unk0xc4 & 0x10) == 0x10) {
        tumble();
    } else if (sim->physics_mode == 1) {
        unk0x004260f0();
    }
    // physicsMode 0 (Unk0x00425920) is not ported: the vehicle stays where it is

    spin.x = limit_to(spin.x, -0.5f, 0.5f);
    spin.y = limit_to(spin.y, -0.5f, 0.5f);
    spin.z = limit_to(spin.z, -0.5f, 0.5f);
}

// in fly and 0x004260f0: a computer vehicle ahead of a human one is slowed down, a human one behind a human one sped
// up; the product is stored as a float
float Vehicle::rubber_band(float value) const {
    const Route& route = sim->route;
    bool found = false;
    for (const Vehicle& other : sim->vehicles) {
        if (other.is_human() && (is_computer() ? other.rank > rank : other.rank < rank)) found = true;
    }
    if (!found) return value;
    const float factor = is_computer() ? (unk0x0c == 0 ? route.easy_computer_slow_down : route.computer_slow_down)
                                       : (unk0x0c == 0 ? route.easy_human_speed_up : route.human_speed_up);
    return F(D(factor) * value);
}

// 0x00424ee0
void Vehicle::fly() {
    const Route& route = sim->route;
    if ((unk0xc4 & 1) == 1) unk0xc4 |= 0x20;
    unk0xc4 &= ~8;

    if (!(unk0xc4 & 0x20)) {
        const float frame_time = route.frame_time;
        const float thrust = rubber_band(F(D(car_type->motor_top_speed[levels[2]]) * car_type->speed * frame_time));

        // the force and the difference to the speed stay in the register (0x00425064 to 0x00425144): only the limit is
        // stored
        double force = D(thrust) * load.x;
        if (force < 0.0f) force = force * car_type->reverse_speed;
        if ((unk0xc4 & 1) == 1) force = D(thrust) + thrust;
        if (bubble_shock_time > 0) force = force * 0.5f;
        if (red_shock_time > 0) force = force * D(0.1f);
        if (shock_time > 0) force = force * D(0.1f);
        if (unk0x108) force = ((static_cast<double>(unk0x108) + 100.0f) * force) * D(0.01f);

        const float limit = F(D(car_type->motor_accel[levels[2]]) * car_type->accel * frame_time * frame_time);
        const double diff = force - speed;
        double delta = diff;
        if (!(diff < limit)) {
            delta = limit;
        } else if (!(diff > -limit)) {
            delta = -limit;
        }

        spin.y = F(D(spin.y) + delta * 0.06283185166739451);
        speed = F(delta + speed);
    }

    const Matrix3 before = matrix;
    Matrix3 rotation{};
    set_rotation(rotation, spin);
    multiply(before, rotation, matrix);
    const float gravity = route.gravity;

    if (velocity.z > 0.0f) {
        velocity.z = F(D(velocity.z) + D(gravity) * 0.69f);
    } else {
        velocity.z += gravity;
    }
    shift(position, velocity);
}

// 0x004253a0: after it turned over
void Vehicle::tumble() {
    const Route& route = sim->route;
    Vec3 friction{-velocity.x, -velocity.y, -velocity.z};

    // machine code: the limit stays in the register, the length is stored
    const double gravity = -D(route.unk0x10f0);
    const float len =
        F(std::sqrt((D(friction.y) * friction.y + D(friction.z) * friction.z) + D(friction.x) * friction.x));
    const double limit = D(route.frame_time) * car_type->sliding_friction * gravity;

    if (len > limit) friction = scaled(friction, F(limit / len));

    shift(velocity, friction);

    Vec3 axis{velocity.y, -velocity.x, 0.0f};
    if (car_type->unk0x1ac > 0.0f) {
        axis.x = F(D(axis.x) / car_type->unk0x1ac);
        axis.y = F(D(axis.y) / car_type->unk0x1ac);
        axis.z = F(D(axis.z) / car_type->unk0x1ac);
    }
    axis = apply_matrix(axis, matrix);
    // x of the difference stays in the register before it is scaled
    axis =
        Vec3{F((D(axis.x) - spin.x) * 0.69f), F(D(F(D(axis.y) - spin.y)) * 0.69f), F(D(F(D(axis.z) - spin.z)) * 0.69f)};
    shift(spin, axis);

    const Matrix3 before = matrix;
    Matrix3 rotation{};
    set_rotation(rotation, spin);
    multiply(before, rotation, matrix);

    const int elapsed = static_cast<int>(sim->frames - static_cast<std::uint32_t>(flip_frame));
    if (elapsed >= route.recover_time) {
        velocity = Vec3{};
        spin = Vec3{};
        Vec3 direction = route.get_point(waypoint, 0.0f);
        direction.x -= position.x;
        direction.y -= position.y;
        direction.z = 0.0f;
        unk0x004231a0(direction);
        for (float& a : wheel_angle) a = 0.0f;
        unk0xc4 = (unk0xc4 & ~0x18) | 0x20;
    } else if (elapsed >= route.turnover_time) {
        unk0xc4 |= 0x10;
        velocity = Vec3{};
        spin = Vec3{};
        position.z = F(D(position.z) + 12.0 / (route.recover_time - route.turnover_time));

        Quat from;
        from.from_matrix(matrix);

        Vec3 direction = route.get_point(waypoint, 0.0f);
        direction.x -= position.x;
        direction.y -= position.y;
        direction.z = 0.0f;
        unk0x004231a0(direction);

        Quat to;
        to.from_matrix(matrix);
        Quat result;
        result.slerp(from, to, F(1.0 / (route.recover_time - elapsed)));
        result.to_matrix(matrix);
    }

    velocity.z = fall(route.gravity, velocity.z);
    shift(position, velocity);
}

// 0x004260f0: every wheel has its own speed and grip. Written after the machine code of the original: a double here
// is a value the original keeps in an x87 register (53 bits), a float is one it stores; the order of every sum is the
// one of the original.
void Vehicle::unk0x004260f0() {
    const Route& route = sim->route;
    const CarType& car = *car_type;
    unk0xc4 &= ~8;

    const float frame_time = route.frame_time;
    Vec3 corners[4];
    get_corners(corners);

    const float top = rubber_band(F(D(car.motor_top_speed[levels[2]]) * car.speed * frame_time));

    float force = F(D(top) * load.x);
    if (force < 0.0f) force = F(D(force) * car.reverse_speed);
    if ((unk0xc4 & 1) == 1) force = F(D(top) + top);
    if (bubble_shock_time > 0) force = F(D(force) * 0.5f);
    if (red_shock_time > 0) force = F(D(force) * 0.1f);
    if (shock_time > 0) force = F(D(force) * 0.1f);
    if (unk0x108) force = F((static_cast<double>(unk0x108) + 100.0f) * force * 0.01f);

    const float limit = F(D(car.motor_accel[levels[2]]) * car.accel * frame_time * frame_time);
    double change = D(force) - speed;
    if (change >= limit) {
        change = limit;
    } else if (change <= -limit) {
        change = -limit;
    }
    speed = F(change + speed);

    double turn_rate = car.turning_rating * (kPi * 0.005);
    if (type == 2) turn_rate *= 0.5f;
    const float steering = F(turn_rate * load.y);

    // toward(): how far unk0x64 moves the balance to the end of -1 to 1
    const auto toward53 = [](float value, float amount) {
        return (amount >= 0.0f ? (1.0f - D(value)) * amount : -((-1.0f - D(value)) * amount)) + value;
    };
    const double sideways = toward53(car.balance.x, unk0x64.x);
    const double lengthways = toward53(car.balance.y, unk0x64.y);
    const Matrix3 original = matrix;
    Matrix3 inverse = matrix;
    float shares[4];

    const float at_front = F((lengthways + 1.0f) * 0.5f);
    const double right = (sideways + 1.0f) * 0.5f;
    const float at_right = F(right);
    shares[0] = F(right * at_front);
    const float at_back = F((1.0f - lengthways) * 0.5f);
    shares[1] = F(D(at_back) * at_right);
    const double left = (1.0f - sideways) * 0.5f;
    shares[3] = F(left * at_front);
    double back_left = left * at_back;
    shares[0] = F(D(shares[0]) + 0.25f);
    shares[1] = F(D(shares[1]) + 0.25f);
    shares[3] = F(D(shares[3]) + 0.25f);
    back_left += 0.25f;
    shares[0] = F(D(shares[0]) * 0.5f);
    shares[1] = F(D(shares[1]) * 0.5f);
    shares[3] = F(D(shares[3]) * 0.5f);
    shares[2] = F(back_left * 0.5f);

    swap_axes(inverse);

    Matrix3 steer[4], back[4], to_car[4], from_car[4];
    for (std::size_t i = 0; i < 4; i++) {
        if (car.drives[i]) {
            if (i == 0 || i == 1) {
                set_rotation(steer[i], Vec3{0.0f, 0.0f, -steering});
            } else {
                set_rotation(steer[i], Vec3{0.0f, 0.0f, steering});
            }
        } else {
            set_identity(steer[i]);
        }
        back[i] = steer[i];
        swap_axes(back[i]);
        multiply(car.inverses[i], steer[i], to_car[i]);
        multiply(back[i], car.rotations[i], from_car[i]);
    }

    Vec3 car_velocity = apply_matrix(velocity, original);
    Vec3 speeds[4];
    for (std::size_t i = 0; i < 4; i++) speeds[i] = apply_matrix(car_velocity, car.rotations[i]);

    // the length of a wheel, (x x + y y) + z z, stays in the register
    const auto wheel_length = [](const Vec3& w) { return std::sqrt(D(w.x) * w.x + D(w.y) * w.y + D(w.z) * w.z); };
    const double most = D(top) + top;
    const double least = D(top) * -2.0f;
    for (std::size_t i = 0; i < 4; i++) {
        double y = D(speeds[i].y) - wheel_length(car.wheels[i]) * car.rotational_inertia_multiplier * spin.z;
        if (y >= most) {
            y = most;
        } else if (y <= least) {
            y = least;
        }
        speeds[i].y = F(y);
    }

    for (std::size_t i = 0; i < 4; i++) turn(speeds[i], to_car[i]);

    const float gravity = -route.unk0x10f0;
    Vec3 forces[4];

    for (std::size_t i = 0; i < 4; i++) {
        Vec3 slip{-speeds[i].x, -speeds[i].y, -speeds[i].z};
        if (car.steers[i]) {
            slip.x = F(D(speed) - speeds[i].x);
            if (force >= 0.0f && slip.x < 0.0f && car.coasting_duration != 0.0f)
                slip.x = F(D(slip.x) / car.coasting_duration);
        } else {
            slip.x = 0.0f;
        }

        const double load_share = D(gravity) * shares[i] * frame_time;
        const double tire = i == 0 || i == 1 ? D(car.tires_front[levels[0]]) * car.front_wheel_traction
                                             : D(car.tires_rear[levels[0]]) * car.rear_wheel_traction;
        float grip = F(tire * load_share);
        if (spin_time > 0) grip = 0.0f;

        // (y y + z z) + x x
        const auto slip_length = [](const Vec3& v) { return std::sqrt((D(v.y) * v.y + D(v.z) * v.z) + D(v.x) * v.x); };
        if (slip_length(slip) > grip) {
            // the dirt that flies up: only the random numbers are used up
            for (int k = 0; k < 5; ++k) sim->effect_random.step();
            slip = scaled(slip, F(D(grip) * car.kinetic_friction_adjust / slip_length(slip)));
        }

        forces[i] = slip;
        speeds[i] = Vec3{F(D(slip.x) + speeds[i].x), F(D(slip.y) + speeds[i].y), F(D(slip.z) + speeds[i].z)};
    }

    const Vec3 old = car_velocity;
    const Vec3 spin_before = spin;
    Vec3 moved = velocity;

    for (std::size_t i = 0; i < 4; i++) {
        turn(speeds[i], from_car[i]);
        turn(forces[i], from_car[i]);
    }

    // the turn of the wheels: (z z + x x) + y y, the spin stays in the register over the four wheels
    double inertia = D(car.moment_of_inertia) * car.weight;
    if (inertia < 0.1f) inertia = 0.1f;
    double turn_z = spin.z;
    for (std::size_t i = 0; i < 4; i++) {
        const Vec3& w = car.wheels[i];
        const double length = std::sqrt((D(w.z) * w.z + D(w.x) * w.x) + D(w.y) * w.y);
        turn_z -= length * forces[i].y * frame_time / inertia;
    }
    const float spin_new_z = F(turn_z);

    for (std::size_t i = 0; i < 4; i++) {
        turn(speeds[i], car.inverses[i]);
        turn(forces[i], car.inverses[i]);
    }

    double total_x = car_velocity.x, total_y = car_velocity.y, total_z = car_velocity.z;
    for (std::size_t i = 0; i < 4; i++) {
        const Vec3 part = scaled(forces[i], frame_time);
        total_x += part.x;
        total_y += part.y;
        total_z += part.z;
    }
    const Vec3 total{F(total_x), F(total_y), F(total_z)};

    for (std::size_t i = 0; i < 4; i++) {
        turn(speeds[i], inverse);
        turn(forces[i], inverse);
    }

    // the heading before the move: x stored, y straight from the register into fpatan
    Vec2 ahead = middle(corners[0], corners[1]);
    Vec2 behind = middle(corners[2], corners[3]);
    const float heading_x = F(D(ahead.x) - behind.x);
    const float before = x87::atan2_f(D(ahead.y) - behind.y, heading_x);

    double old_x = 0, old_y = 0, new_x = 0, new_y = 0;
    for (std::size_t i = 0; i < 4; i++) {
        old_x += corners[i].x;
        old_y += corners[i].y;
        corners[i] =
            Vec3{F(D(speeds[i].x) + corners[i].x), F(D(speeds[i].y) + corners[i].y), F(D(speeds[i].z) + corners[i].z)};
        new_x += corners[i].x;
        new_y += corners[i].y;
    }
    const double old_quarter_x = old_x * 0.25f;
    const float old_quarter_y = F(D(F(old_y)) * 0.25f);
    const double new_quarter_x = D(F(new_x)) * 0.25f;
    const float new_quarter_y = F(D(F(new_y)) * 0.25f);

    // after the move: x of the middles stays in the register, y is stored
    const double ahead_x = (D(corners[0].x) + corners[1].x) * 0.5f;
    const double behind_x = (D(corners[2].x) + corners[3].x) * 0.5f;
    const float ahead_y = F(D(F(D(corners[1].y) + corners[0].y)) * 0.5f);
    const float behind_y = F(D(F(D(corners[2].y) + corners[3].y)) * 0.5f);
    const float now_x = F(ahead_x - behind_x);
    const float now_y = F(D(ahead_y) - behind_y);
    moved.x = F(new_quarter_x - old_quarter_x);
    moved.y = F(D(new_quarter_y) - old_quarter_y);
    turn(moved, original);

    double turned = std::fmod(x87::minus_atan2(before, now_y, now_x), 6.283185307179586);
    turned = std::fmod(turned + 6.2831855f, 6.283185307179586);
    if (turned > 3.141592653589793) turned -= 6.2831855f;

    const auto length53 = [](const Vec3& v) { return std::sqrt(D(v.x) * v.x + D(v.y) * v.y + D(v.z) * v.z); };
    double share = length53(velocity) / (D(top) * 0.3f);
    if (share >= 1.0f) {
        share = 1.0f;
    } else if (share <= 0.0f) {
        share = 0.0f;
    }
    const double rest = 1.0f - share;
    const float rest_f = F(rest);

    car_velocity.x = F(D(F(rest * moved.x)) + total.x * share);
    car_velocity.y = F(D(F(rest * moved.y)) + F(total.y * share));
    car_velocity.z = F(D(F(rest * moved.z)) + F(total.z * share));

    spin.x = F(D(F(spin_before.x * share)) + F(D(rest_f) * spin_before.x));
    spin.y = F(D(F(spin_before.y * share)) + F(D(rest_f) * spin_before.y));
    spin.z = F(D(rest_f) * turned + F(share * spin_new_z));

    if (spin_time <= 0) {
        const double turning = D(car.rotational_inertia_decay) * spin.z;
        spin.z = F(turning);
        const bool forward = car_velocity.x >= 0.0f;
        const bool same = (turning > 0.0) == (load.y > 0.0f);
        double straight = -1;  // below 0: keep
        if (forward == same) {
            straight = car.straight_wheel_force;
        } else {
            const double off = std::fabs(D(load.y));
            if (off < car.straight_wheel_thresh) {
                straight = (D(car.straight_wheel_thresh) - off) * car.straight_wheel_force / car.straight_wheel_thresh;
            }
        }
        if (forward == same || straight != -1) {
            if (straight >= 1.0f) {
                straight = 1.0f;
            } else if (straight <= 0.0f) {
                straight = 0.0f;
            }
            spin.z = F((1.0f - straight) * turning);
        }
    }

    const Matrix3 orientation = matrix;
    Matrix3 rotation{};
    if (spin_time > 0) {
        set_rotation(rotation, Vec3{spin.x, spin.y, F(D(spin.z) * 4.0f)});
    } else {
        set_rotation(rotation, spin);
    }
    multiply(orientation, rotation, matrix);

    velocity = apply_matrix(car_velocity, inverse);
    double fall = route.gravity;
    if (velocity.z > 0.0f) fall *= 0.69f;
    velocity.z = F(fall + velocity.z);
    shift(position, velocity);

    // the weight shift: x of the pull stays in the register
    double pull_x = D(old.x) - car_velocity.x;
    float pull_y = F(D(old.y) - car_velocity.y);
    float pull_z = F(D(old.z) - car_velocity.z);
    const float accel = F(D(car.motor_accel[levels[2]]) * car.accel * frame_time * frame_time);
    pull_x /= accel;
    pull_y = F(D(pull_y) / accel);
    pull_z = F(D(pull_z) / accel);
    // (x x + z z) + y y
    const auto pull_length = [&]() { return std::sqrt((pull_x * pull_x + D(pull_z) * pull_z) + D(pull_y) * pull_y); };
    double length = pull_length();
    if (length > 1.0f) {
        const double inverse_length = 1.0f / length;
        pull_x *= inverse_length;
        pull_y = F(inverse_length * pull_y);
        pull_z = F(inverse_length * pull_z);
    }
    side_axis.x = -pull_y;
    side_axis.y = F(-pull_x);
    pull_x -= unk0x64.x;
    pull_y = F(D(pull_y) - unk0x64.y);
    pull_z = F(D(pull_z) - unk0x64.z);
    length = pull_length();
    if (length > car.max_weight_shift) {
        const double cut = car.max_weight_shift / length;
        pull_x *= cut;
        pull_y = F(cut * pull_y);
        pull_z = F(cut * pull_z);
    }
    unk0x64.x = F(pull_x + unk0x64.x);
    unk0x64.y = F(D(pull_y) + unk0x64.y);
    unk0x64.z = F(D(pull_z) + unk0x64.z);
}

// 0x00427a70
void Vehicle::unk0x00427a70() {
    {
        const Vec3 dir = get_column(matrix, 0);
        const float along = F(D(dir.x) * velocity.x + D(dir.y) * velocity.y);
        unk0xd8 += (unk0xc4 & 4) != 4 ? along : speed;
    }

    const float share =
        F(D(length(velocity)) / (D(car_type->motor_top_speed[levels[2]]) * car_type->speed * sim->route.frame_time));

    // each break leaves before the wheels get their new random bits
    do {
        if (share < 1.0f) {
            if (share > 0.0f && share > 0.1f) {
                if (share <= 0.5f && !(sim->frames & 1)) break;
            } else {
                for (std::uint8_t& u : unk0xf0) u = 0;
                break;
            }
        }
        for (std::uint8_t& u : unk0xf0) u = static_cast<std::uint8_t>(sim->random.step() & 1);
    } while (false);
}

}  // namespace funk::sim
