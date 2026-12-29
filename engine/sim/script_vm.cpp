#include "sim/script_vm.h"

#include <algorithm>
#include <climits>
#include <cstring>

#include "sim/race_sim.h"
#include "sim/script_functions.h"

namespace funk::sim {

namespace {

constexpr int kMaxNesting = 64;           // the structures of the code inside each other
constexpr int kMaxExpressions = 64;       // expressions that need each other
constexpr int kMaxInstructions = 500000;  // one run of the code, the original has no limit but the 500 of a loop
constexpr int kMaxTaskDepth = 20;         // tasks that start each other
constexpr std::size_t kStackSize = 32;

// the integer arithmetic of the scripts wraps around like the machine's
inline int wrap_add(int a, int b) {
    return static_cast<int>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
inline int wrap_sub(int a, int b) {
    return static_cast<int>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}
inline int wrap_mul(int a, int b) {
    return static_cast<int>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
}

}  // namespace

std::uint32_t ScriptVm::word(std::size_t at) {
    if (words_.size() < 2 || at > words_.size() / 2 - 1) {
        set_fault("code beyond the end of the file");
        return 0;
    }
    return static_cast<std::uint32_t>(words_[at * 2]) | (static_cast<std::uint32_t>(words_[at * 2 + 1]) << 8);
}

std::int32_t ScriptVm::int_at(std::size_t at) {
    if (data_.bytes.size() < 4 || at > data_.bytes.size() - 4) {
        set_fault("table beyond the end of the file");
        return 0;
    }
    std::int32_t v;
    std::memcpy(&v, data_.bytes.data() + at, sizeof v);
    return v;
}

void ScriptVm::set_fault(const std::string& why) {
    if (fault_.empty()) fault_ = why;
}

void ScriptVm::note(const std::string& what) {
    if (noted_.insert(what).second) notes_.push_back(what);
}

std::uint32_t ScriptVm::clock() const {
    return clock_;
}

bool ScriptVm::load(RaceSim& sim, const ScriptData& data, const ResBlock& track, std::string& error) {
    *this = ScriptVm{};
    sim_ = &sim;
    data_ = data;
    start_task_ = data.start_task;

    const std::size_t start = data.table_begin(kStart);
    const std::size_t code = data.table_begin(kCode);
    const std::size_t expressions = data.table_begin(kExpressions);
    if (std::max({start, code, expressions}) > data.bytes.size()) {
        error = "a code table beyond the end of the file";
        return false;
    }
    // The original reads the words of the code through pointers into the file, at any byte. Here each of the three
    // tables (BACKYARD.cs has one at an odd byte) goes from its start to the end of the file into one buffer of words;
    // the positions of the code are word numbers in that buffer.
    const auto add = [&](std::size_t from) {
        const std::size_t at = words_.size() / 2;
        words_.insert(words_.end(), data.bytes.begin() + static_cast<std::ptrdiff_t>(from), data.bytes.end());
        if (words_.size() % 2) words_.push_back(0);
        return at;
    };
    start_ = add(start);
    code_ = add(code);
    expressions_ = add(expressions);
    members_ = data.table_begin(kMembers);
    collections_ = data.table_begin(kCollections);

    const auto table_fits = [&](ScriptTable table, std::size_t size, std::int32_t count) {
        return data.table_begin(table) + size * (static_cast<std::size_t>(count) + 1) <= data.table_end(table);
    };
    if (!table_fits(kTasks, 0x24, data.task_count) || !table_fits(kProps, 0x60, data.prop_count) ||
        !table_fits(kSprites, 0x30, data.sprite_count) || !table_fits(kSounds, 0x1c, data.sound_count)) {
        error = "a table is smaller than its count";
        return false;
    }
    if (data.task_count > 0x1000 || data.prop_count > 0x1000 || data.sprite_count > 0x1000 ||
        data.sound_count > 0x1000) {
        error = "a table has too many entries";
        return false;
    }

    const std::size_t variables = (data.table_end(kVariables) - data.table_begin(kVariables)) / 4;
    variables_.resize(variables);
    for (std::size_t i = 0; i < variables; i++) variables_[i] = int_at(data.table_begin(kVariables) + i * 4);

    // Task: 0x24 bytes. The start, the stop time and the target in the file are what the compiler of the scripts left
    tasks.resize(static_cast<std::size_t>(data.task_count) + 1);
    for (std::size_t i = 1; i < tasks.size(); i++) {
        const std::size_t at = data.table_begin(kTasks) + i * 0x24;
        Task& task = tasks[i];
        task.flags = static_cast<std::uint32_t>(int_at(at));
        task.interval = static_cast<std::uint32_t>(int_at(at + 0x04));
        task.code = int_at(at + 0x08);
        task.next_frame = static_cast<std::uint32_t>(int_at(at + 0x0c));
        for (std::size_t k = 0; k < 4; k++) task.stop_time[k] = static_cast<std::uint32_t>(int_at(at + 0x10 + k * 4));
    }

    // 0x00418a20 Prop::Init: the position and rotation start at 0, the frame count is that of the bitmap set
    props.resize(static_cast<std::size_t>(data.prop_count) + 1);
    for (std::size_t i = 1; i < props.size(); i++) {
        const std::size_t at = data.table_begin(kProps) + i * 0x60;
        ScriptProp& prop = props[i];
        prop.flags = static_cast<std::uint32_t>(int_at(at));
        prop.number = int_at(at + 0x04);
        prop.frame = static_cast<std::uint32_t>(int_at(at + 0x08));
        char name[24];
        std::snprintf(name, sizeof name, "file%04lld.bmx", prop.number + 1LL);
        prop.frame_count = std::max(frame_count(track.find(name)), 0);
    }

    sprites.resize(static_cast<std::size_t>(data.sprite_count) + 1);
    for (std::size_t i = 1; i < sprites.size(); i++) {
        const std::size_t at = data.table_begin(kSprites) + i * 0x30;
        ScriptSprite& sprite = sprites[i];
        sprite.number = int_at(at);
        sprite.layer = int_at(at + 0x04);
        sprite.frame_count = int_at(at + 0x08);
        sprite.flags = static_cast<std::uint32_t>(int_at(at + 0x14));
        sprite.frame = static_cast<std::uint32_t>(int_at(at + 0x18));
        sprite.size = static_cast<std::uint32_t>(int_at(at + 0x1c));
        std::memcpy(static_cast<void*>(&sprite.position), data.bytes.data() + at + 0x20, sizeof(Vec3));
    }

    sounds.resize(static_cast<std::size_t>(data.sound_count) + 1);
    for (std::size_t i = 1; i < sounds.size(); i++) {
        const std::size_t at = data.table_begin(kSounds) + i * 0x1c;
        ScriptSound& sound = sounds[i];
        sound.sound = int_at(at);
        sound.unk0x04 = int_at(at + 0x04);
        sound.flags = static_cast<std::uint32_t>(int_at(at + 0x08));
        sound.unk0x0c = int_at(at + 0x0c);
        sound.point = int_at(at + 0x10);
        sound.volume = int_at(at + 0x14);
    }
    if (faulted()) {
        error = fault_;
        return false;
    }

    // 0x00416c90 Script::Load: the start code runs until it ends, then the first task starts and runs
    frames = 0;
    flags &= ~1u;
    clock_ = 0;
    executed_ = 0;
    std::size_t at = start_;
    while (at != kEnd && !faulted()) at = execute(at, kEnd);
    if (start_task_ > 0 && static_cast<std::size_t>(start_task_) < tasks.size()) {
        Task& entry = tasks[static_cast<std::size_t>(start_task_)];
        task_start(entry);
        task_run(entry);
    }
    return true;
}

// 0x00417f00 Script::OnFrame
void ScriptVm::run_frame(std::uint32_t frame) {
    if (faulted()) return;
    clock_ = frame;
    executed_ = 0;
    for (std::size_t i = 1; i < tasks.size() && !faulted(); i++) task_run(tasks[i]);
    sounds_step();
    frames++;
}

// 0x0041b490 TaskList::GetTarget
Vehicle* ScriptVm::target() {
    if (!current_ || current_->target < 0 || static_cast<std::size_t>(current_->target) >= sim_->vehicles.size()) {
        set_fault("a target value outside of a task");
        return nullptr;
    }
    return &sim_->vehicles[static_cast<std::size_t>(current_->target)];
}

Task* ScriptVm::task_at(int number) {
    if (number < 1 || static_cast<std::size_t>(number) >= tasks.size()) {
        set_fault("task " + std::to_string(number) + " does not exist");
        return nullptr;
    }
    return &tasks[static_cast<std::size_t>(number)];
}

void ScriptVm::start_task(int number) {
    if (faulted()) return;
    if (Task* task = task_at(number)) task_start(*task);
}

// 0x0041b2f0 Task::GetValue
int ScriptVm::task_get_value(Task& task, int id) {
    int result = 0;
    switch (id) {
        case 501:
            if (task.target >= 0) result = static_cast<int>(clock() - task.stop_time[task.target & 3]);
            break;
        case 500:
            return (task.flags & 1) == 1;
        default:
            break;
    }
    return result;
}

// 0x0041b340 Task::Start
void ScriptVm::task_start(Task& task) {
    if (task.flags & 1) return;
    task.next_frame = 0;
    task.flags |= 1;
    if (current_) {
        task.target = current_->target;
        return;
    }
    // the vehicle that runs, outside of a vehicle's step the first one
    if (sim_->current_vehicle) {
        task.target = sim_->current_vehicle->index;
    } else {
        task.target = sim_->vehicles.empty() ? -1 : 0;
    }
}

// 0x0041b380 Task::Stop
void ScriptVm::task_stop(Task& task) {
    if ((task.flags & 1) == 1) {
        task.flags &= ~1u;
        if (task.target >= 0) task.stop_time[task.target & 3] = clock();
        task.target = -1;
    }
}

// 0x0041b3b0 Task::Run
void ScriptVm::task_run(Task& task) {
    if ((task.flags & 1) != 1 || clock() < task.next_frame) return;
    if (++depth_ > kMaxTaskDepth) {
        set_fault("tasks start each other too deep");
        depth_--;
        return;
    }
    Task* previous = current_;
    current_ = &task;
    run(task.code);
    current_ = previous;
    depth_--;

    if (task.interval > 0) {
        task.next_frame = task.interval + clock();
    } else {
        task_stop(task);
    }
}

// 0x00416eb0 Script::Run
void ScriptVm::run(int offset) {
    if (offset < 0) {
        set_fault("negative code offset");
        return;
    }
    std::size_t at = code_ + static_cast<std::size_t>(offset);
    while (at != kEnd && !faulted()) at = execute(at, kEnd);
}

// 0x00416f40 Script::Execute: one instruction of the code at the word `at`, returns where the next one is
std::size_t ScriptVm::execute(std::size_t at, std::size_t end) {
    if (++executed_ > kMaxInstructions || nesting_ >= kMaxNesting) {
        set_fault("the code does not end");
        return kEnd;
    }
    nesting_++;
    const unsigned opcode = word(at++);
    std::size_t next = at + (opcode & 0xf);

    switch (opcode) {
        case 0x13:
            if (evaluate(static_cast<int>(word(at)))) {
                const std::size_t stop = code_ + word(at + 1);
                while (next != kEnd && next != stop && !faulted()) next = execute(next, end);
                if (next != kEnd) next = code_ + word(at + 2);
            } else {
                next = code_ + word(at + 1);
                const std::size_t stop = code_ + word(at + 2);
                while (next != kEnd && next != stop && !faulted()) next = execute(next, end);
            }
            break;

        case 0x32: {
            int loops = 0;
            end = code_ + word(at + 1);
            while (!faulted()) {
                if (++loops > 500) {
                    set_fault("a loop ran more than 500 times");
                    break;
                }
                if (!evaluate(static_cast<int>(word(at)))) break;
                const std::size_t start = next;
                while (next != kEnd && !faulted()) {
                    next = execute(next, end);
                    if (next == start) break;
                }
            }
            next = end;
            break;
        }

        case 0x22: {
            const int value = evaluate(static_cast<int>(word(at)));
            std::size_t table = code_ + word(at + 1);
            const int count = static_cast<int>(word(table++));
            const int other = static_cast<int>(word(table++));
            const std::size_t offsets = table;
            table += static_cast<std::size_t>(count);
            const std::size_t values = table;
            table += static_cast<std::size_t>(count);
            int i;
            for (i = 0; i < count && !faulted(); i++) {
                if (value == evaluate(static_cast<int>(word(values + static_cast<std::size_t>(i))))) {
                    next = code_ + word(offsets + static_cast<std::size_t>(i));
                    break;
                }
            }
            if (i == count) next = code_ + static_cast<std::size_t>(other);
            while (next != kEnd && next != table && !faulted()) next = execute(next, table);
            break;
        }

        case 0x40:
            next = end;
            break;

        case 0x50:
            next = kEnd;
            break;

        case 0x61:
            next = code_ + word(at);
            break;

        case 0x71:
            evaluate(static_cast<int>(word(at)));
            break;

        default:
            set_fault("unknown instruction");
            next = kEnd;
            break;
    }
    nesting_--;
    return next;
}

// 0x00417e00 Script::Evaluate: an expression of the table, the operands and the operators in the order they came
int ScriptVm::evaluate(int offset) {
    if (!offset) return 0;
    if (offset < 0) {
        set_fault("negative expression offset");
        return 0;
    }
    if (evaluating_ >= kMaxExpressions) {
        set_fault("expressions need each other without end");
        return 0;
    }
    evaluating_++;
    const int value = evaluate_at(expressions_ + static_cast<std::size_t>(offset));
    evaluating_--;
    return value;
}

int ScriptVm::evaluate_at(std::size_t at) {
    const int count = static_cast<int>(word(at++));
    if (!count) return static_cast<short>(word(at));

    const unsigned mask = word(at++);
    int stack[kStackSize]{};
    int* const top_limit = stack + kStackSize;
    int* top = top_limit;
    unsigned bit = 1;

    for (int i = 0; i < count && !faulted(); i++, bit <<= 1) {
        const unsigned short value = static_cast<unsigned short>(word(at++));
        if (mask & bit) {
            top = operate(value, top, stack, top_limit);
        } else if (top > stack) {
            *--top = static_cast<short>(value);
        } else {
            set_fault("expression stack overflow");
        }
    }

    if (faulted()) return 0;
    if (top != stack + kStackSize - 1) {
        set_fault("expression leaves more than one value");
        return 0;
    }
    return *top;
}

// 0x00417920 Script::Operate: one operator or function on the value stack, returns its new top
int* ScriptVm::operate(unsigned opcode, int* stack, int* low, int* high) {
    const unsigned code = opcode & 0xffff;
    const auto has = [&](std::ptrdiff_t n) { return stack >= low && stack + n <= high; };

    switch (code & 0xf000) {
        case 0x1000:
            if (!has(1)) break;
            switch (code) {
                case 0x1031:
                    *stack = !*stack;
                    break;
                case 0x1021:
                    *stack = ~*stack;
                    break;
                case 0x1011:
                    *stack = wrap_sub(0, *stack);
                    break;
                default:
                    set_fault("unknown operator");
                    break;
            }
            return stack;

        default: {
            const std::ptrdiff_t arguments = code & 0xf;
            if (!has(arguments)) break;
            const int value = call(opcode, stack);
            int* result = stack + arguments - 1;
            if (result < low || result >= high) break;
            *result = value;
            return result;
        }

        case 0x5000: {
            // an operation on the members of a collection: the index, the function and the collection came last
            if (!has(3)) break;
            int result = 0;
            const int index = stack[0];
            const unsigned function = static_cast<unsigned short>(stack[1]);
            stack += 2;
            const int which = *stack;
            const std::ptrdiff_t arguments = function & 0xf;
            if (which < 0 || !has(arguments)) break;
            const std::size_t collection = collections_ + 8 * static_cast<std::size_t>(which);
            const std::size_t first = static_cast<std::size_t>(int_at(collection));
            const int member_count = int_at(collection + 4);

            if (index == 0) {
                for (int i = 0; i < member_count && !faulted(); i++) {
                    *stack = int_at(members_ + (first + static_cast<std::size_t>(i)) * 4);
                    const int value = call(function, stack);
                    if (!result) result = value;
                }
            } else {
                const int i = evaluate(index);
                if (i >= 0 && i < member_count) {
                    *stack = int_at(members_ + (first + static_cast<std::size_t>(i)) * 4);
                    result = call(function, stack);
                }
            }
            stack += arguments - 1;
            if (stack < low || stack >= high) break;
            *stack = result;
            return stack;
        }

        case 0x2000:
        case 0x3000:
        case 0x4000: {
            if (!has(2)) break;
            const int value = *stack++;
            switch (code) {
                case 0x2012:
                    *stack = wrap_add(*stack, value);
                    break;
                case 0x2022:
                    *stack = wrap_sub(*stack, value);
                    break;
                case 0x2032:
                    *stack = wrap_mul(*stack, value);
                    break;
                case 0x2042:
                    if (!value || (value == -1 && *stack == INT_MIN)) {
                        set_fault("divide by zero");
                    } else {
                        *stack /= value;
                    }
                    break;
                case 0x2052:
                    if (!value || (value == -1 && *stack == INT_MIN)) {
                        set_fault("divide by zero");
                    } else {
                        *stack %= value;
                    }
                    break;
                case 0x2062:
                    *stack &= value;
                    break;
                case 0x2072:
                    *stack ^= value;
                    break;
                case 0x2082:
                    *stack |= value;
                    break;
                case 0x2092:  // the machine's shift uses the low 5 bits of the count
                    *stack = static_cast<int>(static_cast<std::uint32_t>(*stack) << (value & 31));
                    break;
                case 0x20a2:
                    *stack >>= (value & 31);
                    break;
                case 0x3012:
                    *stack = *stack < value;
                    break;
                case 0x3022:
                    *stack = *stack <= value;
                    break;
                case 0x3032:
                    *stack = *stack > value;
                    break;
                case 0x3042:
                    *stack = *stack >= value;
                    break;
                case 0x3052:
                    *stack = *stack == value;
                    break;
                case 0x3062:
                    *stack = *stack != value;
                    break;
                case 0x4022:
                    *stack = *stack || value;
                    break;
                case 0x4012:
                    *stack = *stack && value;
                    break;
                default:
                    set_fault("unknown operator");
                    break;
            }
            return stack;
        }
    }

    set_fault("expression stack overflow");
    return high - 1;
}

// 0x00417250 Script::GetValue
int ScriptVm::get_value(int id) {
    switch (id) {
        case 100:
            return static_cast<int>(sim_->vehicles.size());
        case 101:
            return sim_->vehicles.size() > 1;
        case 102:
            return frames;
        case 103:
            return (flags & 1) == 1;
        case 104:
            return start_part();
        default:
            break;
    }
    return 0;
}

// 0x004172c0 Script::SetValue
void ScriptVm::set_value(int id, int value) {
    switch (id) {
        case 103:
            if (value) {
                flags |= 1;
            } else {
                flags &= ~1u;
            }
            break;
        case 104:
            set_start_part(value);
            break;
        default:
            break;
    }
}

// 0x0041db50 Route::GetStartPart
int ScriptVm::start_part() {
    const Route& route = sim_->route;
    if (route.count > 0 && route.loop >= 0 && route.loop < static_cast<int>(route.points.size()))
        return route.points[static_cast<std::size_t>(route.loop)];
    return 0;
}

// 0x0041db70 Route::SetStartPart
void ScriptVm::set_start_part(int part) {
    const std::vector<TrackPart>& parts = sim_->track_parts.parts;
    if (part > 0 && static_cast<std::size_t>(part) < parts.size()) {
        Route& route = sim_->route;
        for (int i = 0; i < route.count && i < static_cast<int>(route.points.size()); i++) {
            if (route.points[static_cast<std::size_t>(i)] == parts[static_cast<std::size_t>(part)].part) route.loop = i;
        }
    }
}

// 0x00417300 Script::Call: the function `opcode` with its arguments, args[0] is the last one pushed
int ScriptVm::call(unsigned opcode, int* args) {
    int result = 0;
    const unsigned code = opcode & 0xffff;

    switch (code) {
        case 0x6031:
            result = args[0];
            break;
        case 0x6023:
            if (TrackPart* part = part_at(args[0])) part_set_value(*part, args[2], args[1]);
            break;
        case 0x6012:
            if (TrackPart* part = part_at(args[0])) result = part_get_value(*part, args[1]);
            break;
        case 0x6041:
            if (TrackPart* part = part_at(args[0]))
                part_set_frame(*part, part->frame >= part->frame_count ? 1 : part->frame + 1);
            break;
        case 0x7030:
            result = 0;
            break;
        case 0x7022:
            if (Vehicle* vehicle = target()) vehicle->set_value(args[1], args[0]);
            break;
        case 0x7011:
            if (Vehicle* vehicle = target()) result = vehicle->get_value(args[0]);
            break;
        case 0x7041:
            if (Vehicle* vehicle = target()) {
                if (const Vec3* where = point(static_cast<unsigned>(args[0]))) vehicle->unk0x00423120(*where);
            }
            break;
        case 0x9031:
            if (Task* task = task_at(args[0])) {
                task_start(*task);
                task_run(*task);
            }
            break;
        case 0x9023:
            // Task::SetValue (0x0041b330) does nothing
            task_at(args[0]);
            break;
        case 0x9012:
            if (Task* task = task_at(args[0])) result = task_get_value(*task, args[1]);
            break;
        case 0x9041:
            if (Task* task = task_at(args[0])) task_stop(*task);
            break;
        case 0xa031:
            if (ScriptSprite* sprite = sprite_at(args[0])) {
                // Sprite::NextFrame (0x00415b20)
                const std::uint32_t frame = sprite->frame + 1;
                sprite_set_frame(*sprite,
                                 frame > static_cast<std::uint32_t>(sprite->frame_count) ? 1 : static_cast<int>(frame));
            }
            break;
        case 0xa023:
            if (ScriptSprite* sprite = sprite_at(args[0])) sprite_set_value(*sprite, args[2], args[1]);
            break;
        case 0xa012:
            if (ScriptSprite* sprite = sprite_at(args[0])) result = sprite_get_value(*sprite, args[1]);
            break;
        case 0xa042:
            if (ScriptSprite* sprite = sprite_at(args[0])) {
                if (const Vec3* where = point(static_cast<unsigned>(args[1]))) {
                    sprite->position = *where;  // Sprite::SetPosition (0x00415ac0)
                    sprite->flags |= 1;
                }
            }
            break;
        case 0xb031:
            if (ScriptSound* sound = sound_at(args[0])) sound_play(*sound);
            break;
        case 0xb023:
            if (ScriptSound* sound = sound_at(args[0])) sound_set_value(*sound, args[2], args[1]);
            break;
        case 0xb012:
            if (ScriptSound* sound = sound_at(args[0])) result = sound_get_value(*sound, args[1]);
            break;
        case 0xb041:
            if (ScriptSound* sound = sound_at(args[0])) sound_stop(*sound);
            break;
        case 0xc022:
            if (args[0] >= 0 && static_cast<std::size_t>(args[0]) < variables_.size()) {
                variables_[static_cast<std::size_t>(args[0])] = args[1];
            } else {
                set_fault("variable " + std::to_string(args[0]) + " does not exist");
            }
            break;
        case 0xc011:
            if (args[0] >= 0 && static_cast<std::size_t>(args[0]) < variables_.size()) {
                result = variables_[static_cast<std::size_t>(args[0])];
            } else {
                set_fault("variable " + std::to_string(args[0]) + " does not exist");
            }
            break;
        case 0xb052:
            if (ScriptSound* sound = sound_at(args[0])) {
                sound->flags |= 4;  // TrackSound::SetPoint (0x0041af20)
                sound->point = args[1];
            }
            break;
        case 0xd011:
            result = 0;  // Track::GetValue (0x00440e50)
            break;
        case 0xe023:
            if (ScriptProp* prop = prop_at(args[0])) prop_set_value(*prop, args[2], args[1]);
            break;
        case 0xe012:
            if (ScriptProp* prop = prop_at(args[0])) result = prop_get_value(*prop, args[1]);
            break;
        case 0xd022:
            track_set_value(args[1], args[0]);
            break;
        case 0xe031:
            if (ScriptProp* prop = prop_at(args[0])) {
                // Prop::NextFrame (0x00418a00)
                prop->frame++;
                if (prop->frame > static_cast<std::uint32_t>(prop->frame_count)) prop->frame = 1;
            }
            break;
        case 0xf031: {
            const int range = args[0];
            if (range > 1) result = static_cast<int>(sim_->random.step() % static_cast<std::uint32_t>(range));
            break;
        }
        case 0xf022:
            set_value(args[1], args[0]);
            break;
        case 0xf011:
            result = get_value(args[0]);
            break;
        default:
            if ((code & ~0xfu) == 0xf050) {
                // a function of the table: the arguments in the order they were written, the number last
                const int count = static_cast<int>(code & 0xf) - 1;
                const int index = args[count];
                int values[15]{};  // a function may read more than the script gives
                for (int i = 0; i < count; i++) values[i] = args[count - 1 - i];
                result = ScriptFunctions::call(*this, index, count, values);
            } else if ((code & ~0xfu) != 0xf060) {
                set_fault("bad opcode " + std::to_string(code));
            }
            break;
    }
    return result;
}

// 0x00416ee0 Script::GetPoint: a reference is an expression for a part of the track, 0 means the target of the task
const Vec3* ScriptVm::point(unsigned reference) {
    if (!(reference & 0x8000)) {
        set_fault("bad point reference");
        return nullptr;
    }
    const int part = evaluate(static_cast<int>(reference & 0x7fff));
    if (part) {
        if (TrackPart* p = part_at(part)) return &p->position;
        return nullptr;
    }
    Vehicle* vehicle = target();
    return vehicle ? &vehicle->position : nullptr;
}

}  // namespace funk::sim
