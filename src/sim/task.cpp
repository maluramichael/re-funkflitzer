// the routines of a track script that run beside the main code
#include "chaos/common.h"
#include "chaos/misc/frameclock.h"
#include "sim/race.h"
#include "sim/script.h"
#include "sim/selection.h"
#include "sim/task.h"

#define SOURCE_FILE "c:\\rcracing\\Dev\\sim\\task.cpp"

extern FrameClock g_raceClock;

// GLOBAL: RCRACERS 0x010d4888
TaskList g_tasks;

// FUNCTION: RCRACERS 0x0041b2f0
int Task::GetValue(int p_id)
{
    int result = 0;

    switch (p_id) {
    case 501:
        if (m_target) {
            result = g_raceClock.m_frames - m_stopTime[m_target->m_index];
        }
        break;
    case 500:
        return (m_flags & 1) == 1;
    }

    return result;
}

// FUNCTION: RCRACERS 0x0041b330
void Task::SetValue(int p_id, int p_value)
{
}

// FUNCTION: RCRACERS 0x0041b340
void Task::Start()
{
    if (!(m_flags & 1)) {
        m_nextFrame = 0;
        m_flags |= 1;

        if (g_tasks.m_current) {
            m_target = g_tasks.m_current->m_target;
            return;
        }

        m_target = g_vehicles.m_current;

        if (!m_target) {
            m_target = &g_vehicles.m_vehicles[0];
        }
    }
}

// FUNCTION: RCRACERS 0x0041b380
void Task::Stop()
{
    if ((m_flags & 1) == 1) {
        m_flags &= ~1;
        m_stopTime[m_target->m_index] = g_raceClock.m_frames;
        m_target = 0;
    }
}

// FUNCTION: RCRACERS 0x0041b3b0
bool Task::Run()
{
    if ((m_flags & 1) == 1 && g_raceClock.m_frames >= m_nextFrame) {
        if (++g_tasks.m_depth > 20) {
            Assert(SOURCE_FILE, 84, "Invalid state", 1);
        }

        Task* previous = g_tasks.m_current;
        g_tasks.m_current = this;
        g_script.Run(m_code);
        g_tasks.m_current = previous;
        g_tasks.m_depth--;

        if (m_interval > 0) {
            m_nextFrame = m_interval + g_raceClock.m_frames;
        } else {
            Stop();
        }

        return 1;
    }

    return 0;
}

// the linker folded TaskList's reset of the running task into this one
// FUNCTION: RCRACERS 0x0041b450
void FrameClock::EndFrame()
{
    m_steps = 0;
}

// FUNCTION: RCRACERS 0x0041b460
void TaskList::RunAll()
{
    Task* task = &m_tasks[1];

    for (int i = 1; i <= m_count; i++, task++) {
        task->Run();
    }
}

// FUNCTION: RCRACERS 0x0041b490
Target* TaskList::GetTarget()
{
    return m_current->m_target;
}
