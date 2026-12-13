#ifndef OPPONENT_H
#define OPPONENT_H

// the computer players
struct Opponent {
    char m_name[0x0c];
    int m_car;
    int m_color;
};

extern Opponent g_opponents[15]; // 0x46a5f8

#endif
