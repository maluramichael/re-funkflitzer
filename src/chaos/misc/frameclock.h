#ifndef FRAMECLOCK_H
#define FRAMECLOCK_H

// hands out the simulation steps, one every 16 ms, SIZE 0x18
class FrameClock {
public:
    FrameClock();
    void Reset();
    bool Tick(); // true as long as a step is due
    void EndFrame(); // 0x41b450, starts counting the steps in a row again

    unsigned int m_frames;   // 0x00
    unsigned int m_now;      // 0x04
    unsigned int m_steps;    // 0x08, taken in a row, at most 6
    unsigned int m_next;     // 0x0c, time of the next step
    unsigned int m_flags;    // 0x10, bit n: m_frames is a multiple of n
    unsigned char m_fixed;   // 0x14, ignore the time, 60 steps in a row
};

#endif
