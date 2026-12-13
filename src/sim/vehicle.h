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

    // not rebuilt yet, names invented
    // the way it looks, overwritten by the next call
    Vector3* GetDirection();                     // 0x4230c0
    void Spin(int p_frames);                     // 0x423370
    void Shock(int p_frames);                    // 0x423470
    void Unk0x004231a0(const Vector3& p_offset); // 0x4231a0, moves the vehicle
    void Sink(int p_frames);                     // 0x4233f0
    void Unk0x004234b0(int p_unused);            // 0x4234b0
    void Setup();                                // 0x4235e0, takes the measures of its car type
    void GetWheelOffset(int p_wheel, Vector3* p_offset); // 0x423b90
    void GetSteering(Vector3* p_offset);         // 0x423c20
    void GetCorners(Vector3* p_corners);         // 0x423c60
    bool IsMoving();                             // 0x423d00
    void SetThrottle(float p_throttle);          // 0x423d60
    void SetWheel(float p_wheel);                // 0x423e90
    void Reset();                                // 0x423fc0
    void GetMatrix(Matrix3* p_matrix);           // 0x424010, of the shadow on the ground

    Matrix3 m_matrix;        // 0x28
    Vector3 m_velocity;      // 0x4c
    Vector3 m_spin;          // 0x58
    char m_unk0x64[0xc];
    ModelData* m_model;      // 0x70
    float m_radius;          // 0x74, of the model
    int m_wheelParts[4];     // 0x78, parts of the model
    int m_steeringPart;      // 0x88
    CarType* m_carType;      // 0x8c
    int m_previousWaypoint;  // 0x90
    int m_waypoint;          // 0x94
    float m_sideForce;       // 0x98
    float m_forwardForce;    // 0x9c
    char m_unk0xa0[0xc];
    Vector2 m_sideAxis;      // 0xac
    Vector2 m_forwardAxis;   // 0xb4
    char m_unk0xbc[8];
    int m_unk0xc4;           // 0xc4, 1 = turbo, 4 = in the air
    char m_unk0xc8[4];
    Vector2 m_load;          // 0xcc, how the body is pushed
    char m_unk0xd4[0x20];
    int m_spinTime;          // 0xf4, frames the vehicle still spins
    int m_bubbleShockTime;   // 0xf8
    int m_redShockTime;      // 0xfc
    int m_shockTime;         // 0x100, set by the octopus
    char m_unk0x104[0x24];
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
