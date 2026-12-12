#include <windows.h>

// point in time in milliseconds
class Timer {
public:
    void Start();

    DWORD m_start; // 0x00
};

// FUNCTION: RCRACERS 0x0044e010
void Timer::Start()
{
    m_start = GetTickCount();
}
