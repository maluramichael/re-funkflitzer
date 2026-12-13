#ifndef SIGNIN_H
#define SIGNIN_H

// the way from the menu to the race: the players sign in, choose a track and a vehicle.
// p_stage: 0 = names, 1 = track, 2 = vehicle, 3 = upgrades
struct Unk0x010dac60 {
    void Unk0x00430300();                             // back to the track selection
    void Unk0x00430350(int p_mode, int p_players);    // sets up and starts a race of that mode
    void StartDemo();                                 // 0x4303d0
    void GoBack(int p_stage);                         // 0x4304c0
    void GoOn(int p_stage);                           // 0x430550

    unsigned int m_players; // 0x00, the humans
    int m_player;           // 0x04, the one who is choosing, from 1
};

extern Unk0x010dac60 g_unk0x010dac60; // 0x10dac60

#endif
