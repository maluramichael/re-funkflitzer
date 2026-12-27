#pragma once
// The interpreter of a track script (Script, Task and TaskList in src/sim/script.h and task.h): the code of the .cs
// file runs word by word in the same order as in the original, with the same integer arithmetic and the same
// random numbers. A script that does something the file cannot mean (a loop that never ends, an index outside a
// table) stops for good: `fault()` says why, the race goes on without it.
#include <array>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "data/resblock.h"
#include "data/script.h"
#include "sim/script_objects.h"
#include "sim/track_parts.h"
#include "sim/vecmath.h"

namespace funk::sim {

class RaceSim;
struct Vehicle;

// Task, SIZE 0x24: one routine of the script that can be run again and again
struct Task {
    std::uint32_t flags = 0;       // 0x00, 1 = started
    std::uint32_t interval = 0;    // 0x04, frames between two runs, 0 = only once
    int code = 0;                  // 0x08, offset of the code in the script
    std::uint32_t next_frame = 0;  // 0x0c
    std::uint32_t stop_time[4]{};  // 0x10, frame it last ended, per player
    int target = -1;               // 0x20, index of the vehicle it runs for, -1 = none
};

class ScriptVm {
public:
    // Reads the tables of the script and runs what Script::Load (0x00416c90) runs: the start code and the first
    // task. `track` holds the files of the props. false with the reason in `error` if the tables are damaged.
    bool load(RaceSim& sim, const ScriptData& data, const ResBlock& track, std::string& error);

    // Script::OnFrame (0x00417f00) for the race clock frame `frame`: runs the started tasks, then counts the frame
    void run_frame(std::uint32_t frame);

    // 0x0041b340 Task::Start for the task `number`, called by a vehicle that enters a part with a task
    void start_task(int number);

    bool faulted() const { return !fault_.empty(); }
    const std::string& fault() const { return fault_; }

    // what the script uses that is not simulated, each kind once
    const std::vector<std::string>& notes() const { return notes_; }

    // Script::m_frames
    int frames = 0;
    // Script::m_flags, 1 = value 103
    std::uint32_t flags = 0;

    std::vector<Task> tasks;  // numbered from 1, entry 0 is not used
    std::vector<ScriptProp> props;
    std::vector<ScriptSprite> sprites;
    std::vector<ScriptSound> sounds;

    // the script functions and the values of the objects reach the race through these
    RaceSim& sim() { return *sim_; }
    // 0x0041b490 TaskList::GetTarget: the vehicle of the running task, nullptr (and a fault) outside of a task
    Vehicle* target();
    std::uint32_t clock() const;
    // 0x00416ee0 Script::GetPoint: the position a script reference points at
    const Vec3* point(unsigned reference);
    // a script value of a kind that is not simulated: reported once, the value is stored or 0
    void note(const std::string& what);
    void set_fault(const std::string& why);

private:
    static constexpr std::size_t kEnd = static_cast<std::size_t>(-1);  // the null pointer of the code

    // a 16-bit word at the word position `at` of words_ (0 and a fault beyond the end)
    std::uint32_t word(std::size_t at);
    // a 32-bit value of the file at a byte position
    std::int32_t int_at(std::size_t at);

    void run(int offset);                                  // 0x00416eb0 Script::Run
    std::size_t execute(std::size_t at, std::size_t end);  // 0x00416f40 Script::Execute
    int evaluate(int offset);                              // 0x00417e00 Script::Evaluate
    int evaluate_at(std::size_t at);
    int* operate(unsigned opcode, int* stack, int* low, int* high);  // 0x00417920 Script::Operate
    int call(unsigned opcode, int* args);                            // 0x00417300 Script::Call
    int get_value(int id);                                           // 0x00417250 Script::GetValue
    void set_value(int id, int value);                               // 0x004172c0 Script::SetValue

    // tasks (src/sim/task.cpp)
    int task_get_value(Task& task, int id);  // 0x0041b2f0
    void task_start(Task& task);             // 0x0041b340
    void task_stop(Task& task);              // 0x0041b380
    void task_run(Task& task);               // 0x0041b3b0
    Task* task_at(int number);

    // track parts, props, sprites and sounds (script_objects.cpp)
    TrackPart* part_at(int number);
    int part_get_value(TrackPart& part, int id);              // 0x00415d10
    void part_set_value(TrackPart& part, int id, int value);  // 0x00415e10
    void part_set_frame(TrackPart& part, int frame);          // 0x00415eb0
    ScriptProp* prop_at(int number);
    int prop_get_value(ScriptProp& prop, int id);              // 0x004182c0
    void prop_set_value(ScriptProp& prop, int id, int value);  // 0x004183d0
    ScriptSprite* sprite_at(int number);
    int sprite_get_value(ScriptSprite& sprite, int id);              // 0x00415920
    void sprite_set_value(ScriptSprite& sprite, int id, int value);  // 0x00415a10
    void sprite_set_frame(ScriptSprite& sprite, int frame);          // 0x00415af0
    ScriptSound* sound_at(int number);
    int sound_get_value(const ScriptSound& sound, int id);        // 0x0041adf0
    void sound_set_value(ScriptSound& sound, int id, int value);  // 0x0041ae60
    void sound_set_playing(ScriptSound& sound, int playing);      // 0x0041ae90
    int sound_volume(const ScriptSound& sound);                   // 0x0041b020 ScaleVolume for a sound at a point
    void sound_play(ScriptSound& sound);                          // 0x0041b050
    void sound_stop(ScriptSound& sound);                          // 0x0041b1a0
    void sounds_step();                                           // 0x0041b210
    // Track::SetValue (0x0041b640), Route::GetStartPart and SetStartPart
    void track_set_value(int id, int value);
    int start_part();
    void set_start_part(int part);

    RaceSim* sim_ = nullptr;
    ScriptData data_;                  // the file, its code and tables do not change
    std::vector<std::uint8_t> words_;  // the code tables from their start, each at an even byte (load)
    std::size_t start_ = 0;            // word positions in words_
    std::size_t code_ = 0;
    std::size_t expressions_ = 0;
    std::size_t members_ = 0;  // byte positions in the file
    std::size_t collections_ = 0;
    int start_task_ = 0;

    int depth_ = 0;               // TaskList::m_depth
    Task* current_ = nullptr;     // TaskList::m_current
    std::uint32_t clock_ = 0;     // the race clock frame the running code sees (g_raceClock.m_frames)
    int nesting_ = 0;             // Execute inside Execute
    int evaluating_ = 0;          // Evaluate inside Evaluate, through the points of the script functions
    bool placing_sound_ = false;  // inside sound_volume
    std::vector<int> variables_;  // the variables of the script (values of the file, then what the code sets)
    int executed_ = 0;            // instructions of the running script, against endless code
    std::string fault_;
    std::set<std::string> noted_;
    std::vector<std::string> notes_;
};

}  // namespace funk::sim
