#ifndef CONTROLFILES_H
#define CONTROLFILES_H

// control<number>.ini of the four players. Methods of Vehicles in the original, declared apart from
// race.h because one more declaration there changes the code of Track::OnLoading.
struct VehicleControls {
    void Load(); // 0x421630
    void Save(); // 0x421670
};

#endif
