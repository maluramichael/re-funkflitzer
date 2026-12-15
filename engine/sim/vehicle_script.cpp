// The values of a vehicle that the track scripts read and write (values 300 to 324). The scripts count in thousandths
// and degrees: a float is cut to an integer with the original's __ftol (rounds to the nearest), an integer becomes
// a float as a product at 53 bits that is rounded when stored.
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

inline int in_thousandths(float value) {
    return x87::ftol(D(value) * D(1000.0f));
}
inline int in_degrees(float radians) {
    return x87::ftol(D(radians) * D(180.0f) * (1.0 / kPi));
}
inline float from_thousandths(int value) {
    return F(static_cast<double>(value) * D(0.001f));
}
inline float from_degrees(int degrees) {
    return F(static_cast<double>(degrees) * (kPi / 180.0));
}

}  // namespace

// 0x0041dd70 Vehicle::GetValue and 0x004238d0 Target::GetValue
int Vehicle::get_value(int id) const {
    switch (id) {
        case 300:
            return index + 1;
        case 301:
            return (type & 3) + 1;  // View::m_unk0x10, the car the player chose (type is that minus 1)
        case 302:
            return static_cast<int>(lap);
        case 303:
            return is_finished();
        case 304:
            return (unk0x134 & 2) == 2;
        case 305:
            return (unk0x134 & 8) == 8;
        case 306:
            return (unk0xc4 & 4) == 4;
        case 307:
            return (unk0xc4 & 8) == 8;
        case 308:
            return in_thousandths(position.x);
        case 309:
            return in_thousandths(position.y);
        case 310:
            return in_thousandths(position.z);
        case 311:
            return in_thousandths(velocity.x);
        case 312:
            return in_thousandths(velocity.y);
        case 313:
            return in_thousandths(velocity.z);
        case 314:
            return in_degrees(spin.x);
        case 315:
            return in_degrees(spin.y);
        case 316:
            return in_degrees(spin.z);
        case 317:
            return bubble_shock_time;
        case 318:
            return red_shock_time;
        case 319:
            return shock_time;
        case 320:
            return spin_time;
        case 321:
            return is_computer();
        case 322:
            return !is_computer();
        case 323:
            return sim->vehicles[static_cast<std::size_t>(index)].is_immune();
        case 324:
            return static_cast<int>(rank);
        default:
            break;
    }
    return 0;
}

// 0x0041de40 Vehicle::SetValue and 0x00423a60 Target::SetValue
void Vehicle::set_value(int id, int value) {
    switch (id) {
        case 304:
            if (value) {
                unk0x134 |= 2;
            } else {
                unk0x134 &= ~2;
            }
            break;
        case 305:
            if (value) {
                unk0x134 |= 8;
            } else {
                unk0x134 &= ~8;
            }
            break;
        case 308:
            position.x = from_thousandths(value);
            break;
        case 309:
            position.y = from_thousandths(value);
            break;
        case 310:
            position.z = from_thousandths(value);
            break;
        case 311:
            velocity.x = from_thousandths(value);
            break;
        case 312:
            velocity.y = from_thousandths(value);
            break;
        case 313:
            velocity.z = from_thousandths(value);
            if (velocity.z > 0.0f) unk0xc4 |= 4;
            break;
        case 314:
            spin.x = from_degrees(value);
            break;
        case 315:
            spin.y = from_degrees(value);
            break;
        case 316:
            spin.z = from_degrees(value);
            break;
        case 317:
            sink(value);
            break;
        case 318:
            red_shock(value);
            break;
        case 319:
            shock(value);
            break;
        case 320:
            spin_around(value);
            break;
        default:
            break;
    }
}

}  // namespace funk::sim
