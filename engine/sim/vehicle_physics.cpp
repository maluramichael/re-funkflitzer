// The physics of a vehicle (src/sim/physics.cpp). The original computes on the x87 unit at 53 bits and rounds when a
// value is stored in a float, so every chain of operations here runs in double and is rounded where the source stores
// into a float variable or member.
#include <cmath>

#include "sim/race_sim.h"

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

// gravity pulls less hard on the way up
inline float lighter(float gravity, float speed) {
    return speed > 0.0f ? F(D(gravity) * 0.69f) : gravity;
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

// Quaternion (src/math/quaternion.cpp), only Tumble uses it
struct Quat {
    float x = 0, y = 0, z = 0, w = 1;

    void from_matrix(const Matrix3& m) {
        static const int next[3] = {1, 2, 0};
        const float trace = F(D(m[0]) + m[3] + m[8]);
        if (trace > 0.0f) {
            float s = F(std::sqrt(D(trace) + 1.0f));
            w = F(D(s) * 0.5f);
            s = F(0.5 / D(s));
            x = F((D(m[7]) - m[5]) * s);
            y = F((D(m[4]) - m[6]) * s);
            z = F((D(m[2]) - m[1]) * s);
        } else {
            float a[3][3];
            float q[4];
            a[0][0] = m[0];
            a[0][1] = m[1];
            a[0][2] = m[4];
            a[1][0] = m[2];
            a[1][1] = m[3];
            a[1][2] = m[5];
            a[2][0] = m[6];
            a[2][1] = m[7];
            a[2][2] = m[8];
            int i = 0;
            if (a[1][1] > a[0][0]) i = 1;
            if (a[2][2] > a[i][i]) i = 2;
            const int j = next[i];
            const int k = next[j];
            float s = F(std::sqrt((D(a[i][i]) - (D(a[j][j]) + a[k][k])) + 1.0f));
            q[i] = F(D(s) * 0.5f);
            if (s != 0.0f) s = F(0.5 / D(s));
            q[3] = F((D(a[k][j]) - a[j][k]) * s);
            q[j] = F((D(a[i][j]) + a[j][i]) * s);
            q[k] = F((D(a[i][k]) + a[k][i]) * s);
            x = q[0];
            y = q[1];
            z = q[2];
            w = q[3];
        }
    }

    void to_matrix(Matrix3& m) const {
        if (std::fabs(x) < 1e-6 && std::fabs(y) < 1e-6 && std::fabs(z) < 1e-6) {
            set_identity(m);
            return;
        }
        const float x2 = x + x, y2 = y + y, z2 = z + z;
        const float wx = F(D(x2) * w), wy = F(D(y2) * w), wz = F(D(z2) * w);
        const float xx = F(D(x2) * x), xy = F(D(y2) * x), xz = F(D(z2) * x);
        const float yy = F(D(y2) * y), yz = F(D(z2) * y), zz = F(D(z2) * z);
        m[0] = F(1.0 - (D(zz) + yy));
        m[1] = xy - wz;
        m[4] = xz + wy;
        m[2] = xy + wz;
        m[3] = F(1.0 - (D(zz) + xx));
        m[5] = yz - wx;
        m[6] = xz - wy;
        m[7] = yz + wx;
        m[8] = F(1.0 - (D(yy) + xx));
    }

    void slerp(const Quat& from, const Quat& to, float t) {
        double cosom = static_cast<double>(from.x) * to.x + static_cast<double>(from.y) * to.y +
                       static_cast<double>(from.z) * to.z + static_cast<double>(from.w) * to.w;
        float sign;
        if (cosom < 0.0) {
            cosom = -cosom;
            sign = -1.0f;
        } else {
            sign = 1.0f;
        }
        double scale0, scale1;
        if (1.0 - cosom > 1e-5) {
            const double omega = std::acos(cosom);
            const double sinom = std::sin(omega);
            scale0 = std::sin((1.0 - t) * omega) / sinom;
            scale1 = std::sin(t * omega) * sign / sinom;
        } else {
            scale0 = 1.0 - t;
            scale1 = sign * t;
        }
        x = F(from.x * scale0 + to.x * scale1);
        y = F(from.y * scale0 + to.y * scale1);
        z = F(from.z * scale0 + to.z * scale1);
        w = F(from.w * scale0 + to.w * scale1);
    }
};

}  // namespace

// 0x004231a0: the matrix from a direction, the side is the direction turned on the up axis
void Vehicle::unk0x004231a0(const Vec3& offset) {
    Vec3 forward = offset;
    Vec3 side = cross_plain(Vec3{0.0f, 0.0f, 1.0f}, forward);
    Vec3 up = cross_local(forward, side);
    normalize_in(forward, Order::Yzx);
    normalize_in(side, Order::Zyx);
    normalize_in(up, Order::Zyx);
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

// 0x004233f0 Vehicle::Sink
void Vehicle::sink(int frames) {
    if (!sim->vehicles[static_cast<std::size_t>(index)].is_immune() && frames > bubble_shock_time)
        bubble_shock_time = frames;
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

// 0x00424230
void Vehicle::tilt(const Vec2& direction, float amount) {
    Vec3 forward = get_column(matrix, 0);
    Vec3 up = get_column(matrix, 2);

    Vec2 offset = direction;
    offset.x = F(D(amount) * offset.x);
    offset.y = F(D(amount) * offset.y);
    forward.x += offset.x;
    forward.y = F(D(offset.y) + forward.y);
    Vec3 side = cross_plain(up, forward);
    // the second component in two steps
    up.x = F(D(forward.y) * side.z - D(forward.z) * side.y);
    {
        float y = forward.z;
        y = F(D(y) * side.x);
        up.y = F(D(y) - D(forward.x) * side.z);
    }
    up.z = F(D(forward.x) * side.y - D(forward.y) * side.x);
    const float factor = F(1.0 / D(length(forward)));
    forward = scaled(forward, factor);
    {
        const float f = F(1.0 / D(length(side)));
        side.x *= f;
        const float factor2 = f;
        side.y *= factor2;
        side.z *= f;
    }
    {
        const float f = F(1.0 / D(length(up)));
        up = scaled(up, f);
    }
    set_column(matrix, 0, forward);
    set_column(matrix, 1, side);
    set_column(matrix, 2, up);
}

// 0x004243d0
void Vehicle::rotate(float angle) {
    const float c = F(std::cos(static_cast<double>(angle)));
    const float s = F(std::sin(static_cast<double>(angle)));

    const auto pair = [&](float& px, float& py) {
        const float x = px;
        px = F(D(x) * c - D(s) * py);
        py = F(D(c) * py + D(x) * s);
    };
    pair(matrix[0], matrix[1]);

    // the second row is written out: the original adds its two products the other way round
    const float x = matrix[2];
    matrix[2] = F(D(x) * c - D(s) * matrix[3]);
    float turned = F(D(x) * s);
    turned = F(D(turned) + D(c) * matrix[3]);
    matrix[3] = turned;

    pair(matrix[6], matrix[7]);
}

// 0x00424450: the four wheels on the ground
void Vehicle::ground() {
    const Grid& grid = sim->grid;
    Vec3 corners[4];
    get_corners(corners);

    int count = 0;
    float impact = 0.0f;
    float bump = 0.0f;
    Vec3 sum{};
    Vec3 normal{};

    // a wheel on the ground: the corner is lifted onto it and counts for the mean
    const auto take_corner = [&](Vec3& corner, float height) {
        sum.x += corner.x;
        sum.y += corner.y;
        count++;
        corner.z = height;
        sum.z += height;
    };

    for (int i = 0; i < 4; i++) {
        const std::size_t c = static_cast<std::size_t>(i);
        const float height = grid.get_height(corners[c]);

        if (!(wheel_contact & (1 << i))) {
            if (corners[c].z <= height) {
                const float depth = height - corners[c].z;
                wheel_contact |= 1 << i;
                if (depth > bump) bump = depth;
                take_corner(corners[c], height);

                const float gravity = -sim->route.unk0x10f0;
                float shock = F(D(sim->route.frame_time) * gravity);
                shock = F(D(shock) * car_type->shocks_shock[levels[1]]);
                shock = F(D(shock) * car_type->shocks);

                grid.get_normal(corners[c], normal);

                const Vec3& corner = car_type->corners[c];
                // where the corner is, and as third value how fast the car rises
                const Vec3 lever{corner.x, corner.y, velocity.z};
                Vec3 v{velocity.x, velocity.y, 0.0f};
                v.z = F(D(lever.y) * spin.x + lever.z - D(lever.x) * spin.y);

                const float speed_down = -dot(normal, v);
                if (speed_down > shock) {
                    float force = F(D(speed_down) - shock);
                    force = F(D(force) * (D(car_type->shocks_cor[levels[1]]) * car_type->landing_cor));
                    if (impact < force) impact = force;
                }
                // the strength of the fall only feeds the landing sound of a human player
            }
        } else if (corners[c].z <= height) {
            const float depth = height - corners[c].z;
            if (depth > bump) bump = depth;
            take_corner(corners[c], height);
        } else {
            wheel_contact &= ~(1 << i);
        }

        touch_part(grid.get_type(corners[c]));
    }

    if (count > 0) {
        const float number = static_cast<float>(count);
        sum.x = F(D(sum.x) / number);
        sum.y = F(D(sum.y) / number);
        sum.z = F(D(sum.z) / number);
    } else {
        sum = position;
    }

    grid.get_normal(sum, normal);

    if (impact > 0.0f) velocity.z = impact;

    Vec3 up = get_column(matrix, 2);
    const float dot_up = dot(up, normal);

    if (dot_up > 0.5f && dot(normal, velocity) < 0.0f) {
        const bool left = (wheel_contact & 1) == 1 || (wheel_contact & 2) == 2;
        const bool right = (wheel_contact & 8) == 8 || (wheel_contact & 4) == 4;
        if (left && right) spin.y = 0.0f;
        const bool front = (wheel_contact & 1) == 1 || (wheel_contact & 8) == 8;
        const bool back = (wheel_contact & 2) == 2 || (wheel_contact & 4) == 4;
        if (front && back) spin.x = 0.0f;
    }

    if (count > 2) {
        const float planar = -F(D(velocity.x) * normal.x + D(velocity.y) * normal.y);
        velocity.z = planar > velocity.z ? planar : velocity.z;
    }

    if (dot_up > 0.0f) {
        const Vec3 front = average(corners[0], corners[1]);
        const Vec3 back = average(corners[3], corners[2]);
        Vec3 forward = difference(front, back);
        Vec3 side = difference(corners[0], corners[1]);
        up = cross_plain(forward, side);
        side = cross_plain(up, forward);
        normalize_in(forward, Order::Zyx);
        normalize_in(side, Order::Yzx);
        normalize_in(up, Order::Xyz);
        set_column(matrix, 0, forward);
        set_column(matrix, 1, side);
        set_column(matrix, 2, up);

        if (!(unk0xc4 & 0x10) && wheel_contact) {
            // the ground plane under the corners, normalised with the terms in the order x z y
            Vec3 plane_normal = up;
            {
                const double x = plane_normal.x, y = plane_normal.y, z = plane_normal.z;
                const float factor = F(1.0 / D(F(std::sqrt(x * x + z * z + y * y))));
                plane_normal.x *= factor;
                plane_normal.y *= factor;
                plane_normal.z *= factor;
            }
            const float plane_distance = -dot(plane_normal, front);

            const Vec3 point = position;
            // first how upright the plane stands, then how high it lies under the car
            double height = plane_normal.z;
            if (F(height) != 0.0f) {
                height = -(D(dot(plane_normal, point)) + plane_distance) / height;
                position.z = F(height + point.z);
            }

            if ((position.z > corners[0].z && position.z > corners[1].z && position.z > corners[3].z &&
                 position.z > corners[2].z) ||
                (position.z < corners[0].z && position.z < corners[1].z && position.z < corners[3].z &&
                 position.z < corners[2].z)) {
                position = average(front, back);
            }
        }
    } else {
        position.z += bump;
    }

    if ((unk0xc4 & 0x10) == 0x10) {
        unk0xc4 &= ~4;
        return;
    }

    if (wheel_contact) {
        unk0xc4 &= ~0x24;
        if (dot(normal, up) > 0.0f || up.z > 0.69f) {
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

// 0x00424ee0
void Vehicle::fly() {
    const Route& route = sim->route;
    if ((unk0xc4 & 1) == 1) unk0xc4 |= 0x20;
    unk0xc4 &= ~8;

    if (!(unk0xc4 & 0x20)) {
        const float frame_time = route.frame_time;
        float thrust = F(D(car_type->motor_top_speed[levels[2]]) * car_type->speed * frame_time);

        // a computer vehicle behind a human one is slowed down, a human one ahead of a human one sped up: the
        // vehicles of this simulation are all computer vehicles, so neither applies

        float force = F(D(thrust) * load.x);
        if (force < 0.0f) force = F(D(force) * car_type->reverse_speed);
        if ((unk0xc4 & 1) == 1) force = thrust + thrust;
        if (bubble_shock_time > 0) force = F(D(force) * 0.5f);
        if (red_shock_time > 0) force = F(D(force) * 0.1f);
        if (shock_time > 0) force = F(D(force) * 0.1f);
        if (unk0x108) force = F((static_cast<double>(unk0x108) + 100.0f) * force * 0.01f);

        const float limit = F(D(car_type->motor_accel[levels[2]]) * car_type->accel * frame_time * frame_time);
        const float diff = force - speed;
        const float delta = limit_to(diff, -limit, limit);

        spin.y += F(D(delta) * (kPi * 0.02f));
        speed += delta;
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

    const float gravity = -route.unk0x10f0;
    const float len = size3(friction);
    float limit = route.frame_time;
    limit = F(D(limit) * car_type->sliding_friction);
    limit = F(D(limit) * gravity);

    if (len > limit) friction = scaled(friction, F(D(limit) / len));

    shift(velocity, friction);

    Vec3 axis{velocity.y, -velocity.x, 0.0f};
    if (car_type->unk0x1ac > 0.0f) {
        axis.x = F(D(axis.x) / car_type->unk0x1ac);
        axis.y = F(D(axis.y) / car_type->unk0x1ac);
        axis.z = F(D(axis.z) / car_type->unk0x1ac);
    }
    axis = apply_matrix(axis, matrix);
    subtract(axis, spin);
    axis = scaled(axis, 0.69f);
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

    velocity.z += lighter(route.gravity, velocity.z);
    shift(position, velocity);
}

// 0x004260f0: every wheel has its own speed and grip
void Vehicle::unk0x004260f0() {
    const Route& route = sim->route;
    const CarType& car = *car_type;
    unk0xc4 &= ~8;

    const float frame_time = route.frame_time;
    Vec3 corners[4];
    get_corners(corners);

    const float top = F(D(car.motor_top_speed[levels[2]]) * car.speed * frame_time);

    // computer vehicles are slowed down while a human is behind them: there is no human here

    float force = F(D(top) * load.x);
    if (force < 0.0f) force = F(D(force) * car.reverse_speed);
    if ((unk0xc4 & 1) == 1) force = top + top;
    if (bubble_shock_time > 0) force = F(D(force) * 0.5f);
    if (red_shock_time > 0) force = F(D(force) * 0.1f);
    if (shock_time > 0) force = F(D(force) * 0.1f);
    if (unk0x108) force = F((static_cast<double>(unk0x108) + 100.0f) * force * 0.01f);

    const float limit = F(D(car.motor_accel[levels[2]]) * car.accel * frame_time * frame_time);
    speed = F(D(within(force - speed, limit)) + speed);

    float steering = F(car.turning_rating * (kPi * 0.005));
    if (type == 2) steering = F(D(steering) * 0.5f);
    steering = F(D(steering) * load.y);

    const float sideways = toward(car.balance.x, unk0x64.x);
    const float lengthways = toward(car.balance.y, unk0x64.y);
    const Matrix3 original = matrix;
    Matrix3 inverse = matrix;
    float shares[4];

    const float at_front = F((D(lengthways) + 1.0f) * 0.5f);
    const float at_right = F((D(sideways) + 1.0f) * 0.5f);
    shares[0] = F(D(at_right) * at_front);
    const float at_back = F((1.0 - D(lengthways)) * 0.5f);
    shares[1] = F(D(at_back) * at_right);
    const float at_left = F((1.0 - D(sideways)) * 0.5f);
    shares[3] = F(D(at_left) * at_front);
    shares[2] = F(D(at_left) * at_back);
    for (float& s : shares) {
        s = F(D(s) + 0.25f);
    }
    for (float& s : shares) {
        s = F(D(s) * 0.5f);
    }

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

    for (std::size_t i = 0; i < 4; i++) {
        speeds[i].y = F(D(speeds[i].y) - D(size3(car.wheels[i])) * car.rotational_inertia_multiplier * spin.z);
        speeds[i].y = limit_to(speeds[i].y, F(D(top) * -2.0f), top + top);
    }

    for (std::size_t i = 0; i < 4; i++) turn(speeds[i], to_car[i]);

    const float gravity = -route.unk0x10f0;
    Vec3 forces[4];

    for (std::size_t i = 0; i < 4; i++) {
        Vec3 slip{-speeds[i].x, -speeds[i].y, -speeds[i].z};

        if (car.steers[i]) {
            slip.x = speed - speeds[i].x;
            if (force >= 0.0f && slip.x < 0.0f && car.coasting_duration != 0.0f)
                slip.x = F(D(slip.x) / car.coasting_duration);
        } else {
            slip.x = 0.0f;
        }

        float grip = F(D(gravity) * shares[i] * frame_time);
        grip = F(D(grip) * (i == 0 || i == 1 ? D(car.tires_front[levels[0]]) * car.front_wheel_traction
                                             : D(car.tires_rear[levels[0]]) * car.rear_wheel_traction));
        if (spin_time > 0) grip = 0.0f;

        if (slip_size(slip) > grip) {
            // the dirt that flies up: only the random numbers are used up
            for (int k = 0; k < 5; ++k) sim->effect_random.step();
            slip = scaled(slip, F(D(grip) * car.kinetic_friction_adjust / D(slip_size(slip))));
        }

        forces[i] = slip;
        shift(speeds[i], slip);
    }

    const Vec3 old = car_velocity;
    Vec3 total = car_velocity;
    Vec3 spin_new = spin;
    Vec3 moved = velocity;
    Vec3 other = spin;

    for (std::size_t i = 0; i < 4; i++) {
        turn(speeds[i], from_car[i]);
        turn(forces[i], from_car[i]);
    }

    const float inertia = F(D(car.moment_of_inertia) * car.weight);
    for (std::size_t i = 0; i < 4; i++) {
        spin_new.z = F(D(spin_new.z) - D(size3(car.wheels[i])) * forces[i].y * frame_time / at_least(inertia, 0.1f));
    }

    for (std::size_t i = 0; i < 4; i++) {
        turn(speeds[i], car.inverses[i]);
        turn(forces[i], car.inverses[i]);
    }

    for (std::size_t i = 0; i < 4; i++) {
        const Vec3 part = scaled(forces[i], frame_time);
        shift(total, part);
    }

    for (std::size_t i = 0; i < 4; i++) {
        turn(speeds[i], inverse);
        turn(forces[i], inverse);
    }

    Vec3 old_center{};
    Vec3 new_center{};
    Vec2 ahead = middle(corners[0], corners[1]);
    Vec2 behind = middle(corners[2], corners[3]);
    Vec2 heading{ahead.x - behind.x, ahead.y - behind.y};

    const float before = F(std::atan2(static_cast<double>(heading.y), static_cast<double>(heading.x)));
    for (std::size_t i = 0; i < 4; i++) {
        shift(old_center, corners[i]);
        shift(corners[i], speeds[i]);
        shift(new_center, corners[i]);
    }

    old_center = scaled(old_center, 0.25f);
    new_center = scaled(new_center, 0.25f);
    ahead = middle(corners[0], corners[1]);
    behind = middle(corners[2], corners[3]);
    heading = Vec2{ahead.x - behind.x, ahead.y - behind.y};
    moved.x = new_center.x - old_center.x;
    moved.y = new_center.y - old_center.y;
    turn(moved, original);

    float turned =
        F(std::fmod(D(before) - D(F(std::atan2(static_cast<double>(heading.y), static_cast<double>(heading.x)))),
                    6.283185307179586));
    turned = F(std::fmod(D(turned) + 6.2831855f, 6.283185307179586));
    if (turned > 3.141592653589793) turned = F(D(turned) - 6.2831855f);

    const float share = limit_to(F(D(size3(velocity)) / (D(top) * 0.3f)), 0.0f, 1.0f);

    car_velocity = scaled(total, share);
    const float rest = F(1.0 - D(share));
    shift(car_velocity, scaled(moved, rest));
    other.z = turned;
    spin = scaled(spin_new, share);
    shift(spin, scaled(other, rest));

    if (spin_time <= 0) {
        spin.z = F(D(car.rotational_inertia_decay) * spin.z);
        const bool forward = car_velocity.x >= 0.0f;
        const bool same = (spin.z > 0.0f) == (load.y > 0.0f);
        if (forward == same) {
            spin.z = F(D(spin.z) * (1.0 - D(limit_to(car.straight_wheel_force, 0.0f, 1.0f))));
        } else if (std::fabs(load.y) < car.straight_wheel_thresh) {
            const float straight = F((D(car.straight_wheel_thresh) - D(F(std::fabs(D(load.y))))) *
                                     car.straight_wheel_force / car.straight_wheel_thresh);
            spin.z = F(D(spin.z) * (1.0 - D(limit_to(straight, 0.0f, 1.0f))));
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
    velocity.z += lighter(route.gravity, velocity.z);
    shift(position, velocity);

    const float accel = F(D(car.motor_accel[levels[2]]) * car.accel * frame_time * frame_time);
    Vec3 pull = difference(old, car_velocity);
    pull.x = F(D(pull.x) / accel);
    pull.y = F(D(pull.y) / accel);
    pull.z = F(D(pull.z) / accel);

    float len = size3(pull);
    if (len > 1.0f) pull = scaled(pull, F(1.0 / D(len)));

    side_axis.x = -pull.y;
    side_axis.y = -pull.x;
    subtract(pull, unk0x64);
    len = size3(pull);
    if (len > car.max_weight_shift) pull = scaled(pull, F(D(car.max_weight_shift) / len));
    shift(unk0x64, pull);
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
