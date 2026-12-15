// The engine sounds of the vehicles (src/sim/enginesound.cpp). They only write sound commands; nothing here is read
// back by the race.
#include <algorithm>
#include <cmath>

#include "sim/race_sim.h"

namespace funk::sim {

namespace {

inline float clamp_range(float value, float low, float high) {
    return value >= high ? high : (value <= low ? low : value);
}

// BLEND(x, a, b): a at 0, b at 1
inline int blend(float x, int a, int b) {
    return x <= 0.0f ? a : (x >= 1.0f ? b : a - static_cast<int>(x * static_cast<float>(a - b)));
}

}  // namespace

// 0x0040c540 UpdateEngineSound with SetRpm, SetSideLoad, SetPush and EngineSound::Update (0x0040c450)
void RaceSim::update_engine_sound(const Vehicle& vehicle) {
    if (!sound.enabled) return;
    EngineSound& engine = engine_sounds[static_cast<std::size_t>(vehicle.index) % engine_sounds.size()];
    const CarType& car = *vehicle.car_type;
    // column 0 of the matrix is the way the vehicle looks
    const float forward_x = vehicle.matrix[0];
    const float forward_y = vehicle.matrix[2];
    const float forward_z = vehicle.matrix[6];
    const float ahead =
        forward_x * vehicle.velocity.x + forward_y * vehicle.velocity.y + forward_z * vehicle.velocity.z;
    float rpm = ahead / (car.motor_top_speed[vehicle.levels[2]] * car.speed * route.frame_time);
    rpm = clamp_range(rpm, -1.0f, 1.0f);

    const float change = vehicle.load.y - engine.push;
    engine.rpm = clamp_range(static_cast<float>(rpm * 0.9), -1.0f, 1.0f);
    engine.side_load = clamp_range(vehicle.load.x, -1.0f, 1.0f);
    engine.push = vehicle.load.y;
    engine.position = vehicle.position;

    // a jolt of the engine (0xbdd) when the push changes: the player does not start it while it still plays
    if (std::fabs(change) >= 0.2f && std::fabs(engine.push) >= 0.2f) {
        const int volume = static_cast<int>(
            sound.loudness ? sound.loudness(engine.position.x, engine.position.y, engine.position.z) * 0.7f : 70.0f);
        if (volume > 0) sound.start(0xbdd, false, volume);
    }
}

// 0x0040c670 UpdateEngineSounds: 0xbda is the loop of an engine that is working, 0xbd9 the one of a standing engine
void RaceSim::update_engine_sounds() {
    if (!sound.enabled) return;
    float loudest = 0.0f;
    for (const EngineSound& engine : engine_sounds) {
        if (std::fabs(engine.side_load) >= 0.05f) {
            const int loudness =
                sound.loudness ? sound.loudness(engine.position.x, engine.position.y, engine.position.z) : 100;
            const float level = std::fabs(engine.rpm) * static_cast<float>(loudness) * 0.01f;
            loudest = std::max(loudest, level);
        }
    }
    int high = 0;
    int low = 75;
    if (loudest >= 0.15f) {
        high = blend(loudest, 75, 100);
        low = 0;
    }
    sound.update(0xbda, true, high);
    sound.update(0xbd9, true, low);
}

}  // namespace funk::sim
