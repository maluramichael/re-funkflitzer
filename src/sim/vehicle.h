#ifndef VEHICLE_H
#define VEHICLE_H

#include "math/vector3.h"
#include "sim/pickups.h"
#include "sim/selection.h"
#include "sim/weapons.h"

class IniFile;
class VModel;
struct CarType;
struct ModelData;
struct Message;

// four values of a vehicle that are not known yet
struct Forces {
    float m_value[4];

    void Clear()
    {
        for (int i = 0; i < 4; i++) {
            m_value[i] = 0.0f;
        }
    }
};

// one vehicle of a race, SIZE 0x498; name invented. Target stands for the part of it that is
// built by the vehicle physics, whose functions are not rebuilt yet.
struct Vehicle : public Target {
    Vehicle();

    // the properties 300 to 324 of the scripts
    int GetValue(int p_id);
    void SetValue(int p_id, int p_value);

    void Finish();                // the race is over for this vehicle
    void CountLap();
    void EnterPart(int p_part);   // of the track
    void LoadAI(int p_unused);    // section [AI] of the .ini of the game
    void LoadDriving(IniFile* p_ini, const char* p_section);
    bool OnInput(const Message& p_message);
    bool OnStep(const Message& p_message);
    bool OnDraw(const Message& p_message);
    void UpdateProgress();        // how far along the way the vehicle is
    void DrawShadow();
    void UpdateSway();
    void UpdateEffects();         // dust and water
    void DrawDebugBox();
    void DrawDebugControl();
    // the computer player: throttle, wheel and whether to use the pickup
    void Think(float* p_throttle, float* p_wheel, bool* p_fire);
    void UpdateForces();          // of the joystick

    // the property 323 of the scripts, nothing can spin or shock it then
    bool IsImmune() const { return (m_unk0x134 & 0x20) == 0x20; }

    // names invented
    // the way it looks, overwritten by the next call
    Vector3* GetDirection();                     // 0x4230c0
    void Spin(int p_frames);                     // 0x423370
    void Shock(int p_frames);                    // 0x423470
    void Unk0x004231a0(const Vector3& p_offset); // 0x4231a0, moves the vehicle
    void Sink(int p_frames);                     // 0x4233f0
    bool Unk0x004234b0(int p_unused);            // 0x4234b0, one step
    void Setup();                                // 0x4235e0, takes the measures of its car type
    void GetWheelOffset(int p_wheel, Vector3* p_offset); // 0x423b90
    void GetSteering(Vector3* p_offset);         // 0x423c20
    void GetCorners(Vector3* p_corners);         // 0x423c60
    int IsMoving();                              // 0x423d00
    void SetThrottle(float p_throttle);          // 0x423d60
    void SetWheel(float p_wheel);                // 0x423e90
    void Reset();                                // 0x423fc0
    void GetMatrix(Matrix3* p_matrix);           // 0x424010, of the shadow on the ground
    void TouchPart(int p_part);                  // 0x423320, what a wheel is on
    void RedShock(int p_frames);                 // 0x423430
    void Tilt(const Vector2& p_direction, float p_amount); // 0x424230
    void Rotate(const float& p_angle);           // 0x4243d0
    void Ground();                               // 0x424450, the four wheels on the ground
    void Move();                                 // 0x424df0, one step
    void Fly();                                  // 0x424ee0
    void Tumble();                               // 0x4253a0, after it turned over
    void Unk0x00425920();                        // 0x425920, driving
    void Unk0x004260f0();                        // 0x4260f0, the other way of driving
    void Unk0x00427a70();                        // 0x427a70
    void Collide(const Vector3* p_before);       // 0x410830
    // names invented, what the grid answers (the rest is VehicleCollision in collision.cpp). Exactly these
    // four: the number of declarations here decides two commutative operands in Track::OnLoading
    bool CheckWalls(const Vector3* p_position, Vector2* p_normal);    // 0x410cc0
    bool CheckSteps(const Vector3* p_position, Vector2* p_normal);    // 0x410dd0
    void GetWallNormal(const Vector3* p_position, Vector2* p_normal); // 0x410f50
    void GetStepNormal(const Vector3* p_position, Vector2* p_normal); // 0x411270

    Matrix3 m_matrix;        // 0x28
    Vector3 m_velocity;      // 0x4c
    Vector3 m_spin;          // 0x58
    Vector3 m_unk0x64;       // 0x64
    ModelData* m_model;      // 0x70
    float m_radius;          // 0x74, of the model
    int m_wheelParts[4];     // 0x78, parts of the model
    int m_steeringPart;      // 0x88
    CarType* m_carType;      // 0x8c
    int m_previousWaypoint;  // 0x90
    int m_waypoint;          // 0x94
    float m_sideForce;       // 0x98
    float m_forwardForce;    // 0x9c
    float m_unk0xa0;         // 0xa0
    float m_unk0xa4;         // 0xa4
    float m_unk0xa8;         // 0xa8
    Vector2 m_sideAxis;      // 0xac
    Vector2 m_forwardAxis;   // 0xb4
    float m_speedShare;      // 0xbc, of the top speed, 0 to 1
    float m_unk0xc0;         // 0xc0
    int m_unk0xc4;           // 0xc4, 1 = turbo, 4 = in the air
    int m_wheelContact;      // 0xc8, one bit per wheel that is on the ground
    Vector2 m_load;          // 0xcc, how the body is pushed
    float m_speed;           // 0xd4, forward
    float m_unk0xd8;         // 0xd8
    Forces m_wheelAngle;     // 0xdc
    int m_flipFrame;         // 0xec, when it turned over
    unsigned char m_unk0xf0[4]; // 0xf0, one per wheel
    int m_spinTime;          // 0xf4, frames the vehicle still spins
    int m_bubbleShockTime;   // 0xf8
    int m_redShockTime;      // 0xfc
    int m_shockTime;         // 0x100, set by the octopus
    int m_unk0x104;          // 0x104, of the part of the track under it
    int m_unk0x108;          // 0x108, speeds up
    Vector3 m_overlapPosition; // 0x10c, pushed out of the vehicle it overlaps
    Vector2 m_wallNormal;      // 0x118
    float m_wallSpeed;         // 0x120, how hard it hit the wall
    int m_wallFrames;          // 0x124, still pushing out of the wall
    int m_control;           // 0x128, 0 = axes, 1 = direction, 2 = computer
    float m_wheel;           // 0x12c
    float m_throttle;        // 0x130
    int m_unk0x134;          // 0x134, flags
    BitmapSet* m_texture;    // 0x138
    BitmapSet* m_shadowTexture; // 0x13c
    ModelData* m_shadowModel;   // 0x140
    Vector2 m_sway;          // 0x144
    Vector2 m_swayVelocity;  // 0x14c
    Trail m_trails[2];       // 0x154, behind the rear wheels
    Billboard m_splash;      // 0x414
    Vector3 m_splashPosition; // 0x420
    bool m_horn;             // 0x42c
    int m_progressFrame;     // 0x430, when the last waypoint was passed
    unsigned int m_lap;      // 0x434
    int m_score;             // 0x438
    float m_progress;        // 0x43c
    unsigned int m_rank;     // 0x440
    unsigned int m_previousRank; // 0x444
    unsigned int m_rankFrame;    // 0x448, when the rank changed
    int m_driveFrame;        // 0x44c
    PickupSlot m_pickup;     // 0x450
    VModel* m_picture;       // 0x460, the arrow and the messages above the view
    int m_unk0x464;          // 0x464
    int m_aiDelay;           // 0x468
    float m_aiThrottle;      // 0x46c
    float m_unk0x470;        // 0x470, throttle of the computer player
    float m_unk0x474;        // 0x474, its wheel
    float m_throttleBleedWheelThresh; // 0x478
    float m_throttleBleedWheelAmount; // 0x47c
    float m_maxThrottleAccel;         // 0x480
    float m_dirToWheelRatio;          // 0x484
    float m_cornerCutAmount;          // 0x488
    Vector3 m_aim;           // 0x48c, where the computer steers to
};

#endif
