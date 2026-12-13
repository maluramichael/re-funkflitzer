#ifndef TASK_H
#define TASK_H

struct Target;

// one routine of the script of a track that can be run again and again, name from the source
// file sim/task.cpp, SIZE 0x24
struct Task {
    // the properties 500 and 501 of the scripts
    int GetValue(int p_id);                // 0x41b2f0
    void SetValue(int p_id, int p_value);  // 0x41b330
    void Start();                          // 0x41b340
    void Stop();                           // 0x41b380
    bool Run();                            // 0x41b3b0, true if the code ran

    unsigned int m_flags;        // 0x00, 1 = started
    unsigned int m_interval;     // 0x04, frames between two runs, 0 = only once
    int m_code;                  // 0x08, offset of the code in the script
    unsigned int m_nextFrame;    // 0x0c
    unsigned int m_stopTime[4];  // 0x10, frame it last ended, per player
    Target* m_target;            // 0x20, the vehicle it runs for
};

// the tasks of the loaded script, name invented
struct TaskList {
    void RunAll();       // 0x41b460
    Target* GetTarget(); // 0x41b490, of the running task

    Task* m_tasks;    // 0x00, numbered from 1, entry 0 is not used
    int m_count;      // 0x04
    Task* m_current;  // 0x08, the running one
    int m_depth;      // 0x0c, tasks that started each other
};

extern TaskList g_tasks; // 0x10d4888

#endif
