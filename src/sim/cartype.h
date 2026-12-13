#ifndef CARTYPE_H
#define CARTYPE_H

#include "math/vector3.h"

// only cartype.cpp builds the constructors of the global, everyone else sees plain vectors
#ifdef CARTYPE_CONSTRUCTORS
#include "sim/weapons.h"
typedef TrailPoint CarPoint;
struct CarTurn : public Matrix3 {
    CarTurn() {}
    void operator=(const Matrix3& p_other) { Matrix3::operator=(p_other); }
};
#else
// macros, not typedefs: one more symbol reorders the operands in track.cpp
#define CarPoint Vector3
#define CarTurn Matrix3
#endif

// the measures and settings of one kind of car, name invented, SIZE 0x474
struct CarType {
    void Init();         // 0x41d110, the box, the wheels and the ground mask
    void LoadSettings(); // 0x41c9a0, from the .ini of the game, section m_name

    const char* m_name;       // 0x000
    float m_length;           // 0x004
    float m_width;            // 0x008
    Vector3 m_balance;        // 0x00c, of the mass inside the box, -1 to 1
    Vector3 m_center;         // 0x018, the point the car turns around
    CarPoint m_corners[4];    // 0x024
    CarPoint m_wheels[4];     // 0x054, the corners seen from m_center
    CarTurn m_rotations[4];   // 0x084, turns a wheel onto the x axis
    CarTurn m_inverses[4];    // 0x114
    bool m_steers[4];         // 0x1a4
    bool m_drives[4];         // 0x1a8
    float m_unk0x1ac;         // 0x1ac
    int m_maskSize;           // 0x1b0, at most 21
    unsigned char m_mask[21 * 21]; // 0x1b4, a filled circle

    // 0 to 100
    int m_speedRating;    // 0x370
    int m_accelRating;    // 0x374
    int m_turningRating;  // 0x378
    int m_shocksRating;   // 0x37c
    int m_weightRating;   // 0x380
    int m_tractionRating; // 0x384

    float m_speed;                       // 0x388
    float m_accel;                       // 0x38c
    float m_turning;                     // 0x390
    float m_shocks;                      // 0x394
    float m_weight;                      // 0x398
    float m_traction;                    // 0x39c
    float m_frontWheelTraction;          // 0x3a0
    float m_rearWheelTraction;           // 0x3a4
    float m_momentOfInertia;             // 0x3a8
    float m_maxWeightShift;              // 0x3ac
    float m_kineticFrictionAdjust;       // 0x3b0
    float m_rotationalInertiaMultiplier; // 0x3b4
    float m_rotationalInertiaDecay;      // 0x3b8
    float m_coastingDuration;            // 0x3bc
    float m_straightWheelThresh;         // 0x3c0
    float m_straightWheelForce;          // 0x3c4
    float m_reverseSpeed;                // 0x3c8
    float m_vehicleCollideCor;           // 0x3cc
    float m_vehicleCollideXRoll;         // 0x3d0
    float m_vehicleCollideYRoll;         // 0x3d4
    float m_wallCollideCor;              // 0x3d8
    float m_wallCollideXRoll;            // 0x3dc
    float m_wallCollideYRoll;            // 0x3e0
    float m_landingCor;                  // 0x3e4
    float m_landingXRotMult;             // 0x3e8
    float m_landingYRotMult;             // 0x3ec
    float m_slidingFriction;             // 0x3f0
    float m_maxThrottleDelta;            // 0x3f4
    float m_maxWheelDelta;               // 0x3f8

    // one value per upgrade level
    float m_tiresFront[5];    // 0x3fc
    float m_tiresRear[5];     // 0x410
    float m_shocksShock[5];   // 0x424
    float m_shocksCor[5];     // 0x438
    float m_motorTopSpeed[5]; // 0x44c
    float m_motorAccel[5];    // 0x460
};

extern CarType g_carTypes[4]; // 0x10d5088

void InitCarTypes(); // 0x41c900, names and driven wheels

#endif
