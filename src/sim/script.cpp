// the game logic of a track: loading of the .cs file and the interpreter of its code
#include "chaos/common.h"
#include "chaos/io/resource.h"
#include "chaos/misc/frameclock.h"
#include "chaos/misc/random.h"
#include "sim/messages.h"
#include "sim/pickups.h"
#include "sim/props.h"
#include "sim/race.h"
#include "sim/script.h"
#include "sim/selection.h"
#include "sim/sprite.h"
#include "sim/track.h"
#include "sim/trackpart.h"
#include "sim/view.h"
#include "sim/vmodel.h"

#include <stdio.h>
#include <string.h>

#define SOURCE_FILE "c:\\rcracing\\Dev\\Sim\\script.cpp"

// SYNTHETIC: RCRACERS 0x00416ac0
// $E5

// SYNTHETIC: RCRACERS 0x00416ad0
// $E2

// SYNTHETIC: RCRACERS 0x00416ae0
// $E4

// SYNTHETIC: RCRACERS 0x00416af0
// $E3

// GLOBAL: RCRACERS 0x010d2e08
Script g_script;

// FUNCTION: RCRACERS 0x00416b00
Script::Script()
{
    m_frames = 0;
    m_file = 0;
    m_flags = 0;
}

// FUNCTION: RCRACERS 0x00416b20
Script::~Script()
{
    Release();
}

// FUNCTION: RCRACERS 0x00416b30
void Script::Release()
{
    m_flags = 0;
    g_props.Release();
    g_models.Reset();
    g_pickups.Release();
    g_sprites.Release();
    FreeLoaded(m_file);
    m_file = 0;
    g_tasks.m_tasks = 0;
    g_sprites.m_sprites = 0;
    g_trackSounds.m_sounds = 0;
    g_trackParts.m_parts = 0;
    g_props.m_entries = 0;
}

// FUNCTION: RCRACERS 0x00416b90
bool IsScript(const ScriptFile* p_file)
{
    if (p_file && p_file->m_magic == 0xacacacac && p_file->m_version == 0x27) {
        return 1;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00416bb0
void Script::SetData(ScriptFile* p_file)
{
    m_file = p_file;
    m_base = (char*) (p_file + 1);
    m_header = (ScriptHeader*) m_base;
    m_variables = (int*) (m_base + m_header->m_variables);
    m_code = (unsigned short*) (m_base + m_header->m_code);
    m_members = (int*) (m_base + m_header->m_members);
    g_tasks.m_tasks = (Task*) (m_base + m_header->m_unk0x4888);
    g_tasks.m_count = *(int*) (m_base + m_header->m_count0x4888);
    g_sprites.m_sprites = (Sprite*) (m_base + m_header->m_sprites);
    g_sprites.m_count = *(int*) (m_base + m_header->m_spriteCount);
    g_trackSounds.m_sounds = (TrackSound*) (m_base + m_header->m_unk0x4878);
    g_trackSounds.m_count = *(int*) (m_base + m_header->m_count0x4878);
    g_trackParts.m_parts = (TrackPart*) (m_base + m_header->m_parts);
    g_trackParts.m_count = *(int*) (m_base + m_header->m_partCount);
    g_props.m_entries = (Prop*) (m_base + m_header->m_unk0x2e38);
    g_props.m_count = *(int*) (m_base + m_header->m_count0x2e38);
}

// FUNCTION: RCRACERS 0x00416c90
bool Script::Load()
{
    Release();

    char path[40];
    m_frames = 0;
    sprintf(path, "%s.cs", g_track.m_info.m_name);

    ScriptFile* file = (ScriptFile*) g_resources.Load(path, 1, 0, 0);

    if (!IsScript(file)) {
        Assert(SOURCE_FILE, 125, Format("invalid script data: %s", path), 1);
    }

    SetData(file);
    m_flags &= ~1;
    g_trackParts.MapParts();
    g_models.Reset();
    g_pickups.Load();
    g_props.Init();
    // TaskList has no function of its own here, the linker folded it into this one
    ((FrameClock*) &g_tasks)->EndFrame();
    g_trackSounds.Reset();
    g_sprites.Load();
    g_messages.Hide();
    g_vehicles.Load();
    g_views.Reset();

    unsigned short* code = (unsigned short*) (m_base + m_header->m_start);

    while (code) {
        code = Execute(code, 0);
    }

    Task* entry = &g_tasks.m_tasks[m_file->m_unk0x08];
    entry->Start();
    entry->Run();
    Unk0x004018f0(GetTitle());
    return 1;
}

// FUNCTION: RCRACERS 0x00416dd0
const char* Script::GetTitle()
{
    if (m_file) {
        return m_base + (m_header->m_strings + m_file->m_title);
    }

    return "";
}

// FUNCTION: RCRACERS 0x00416df0
bool ReadScriptInfo(const char* p_name, ScriptInfo* p_info)
{
    bool result = 0;

    char path[20];
    sprintf(path, "%s.cs", p_name);

    ScriptFile* file = (ScriptFile*) g_resources.Load(path, 0, 0, 0);

    if (file) {
        if (IsScript(file)) {
            ScriptHeader* header = (ScriptHeader*) (file + 1);
            char* strings = (char*) header + header->m_strings;

            strncpy(p_info->m_name, p_name, sizeof(p_info->m_name));
            strncpy(p_info->m_title, strings + file->m_title, sizeof(p_info->m_title));
            strncpy(p_info->m_description, strings + file->m_description, sizeof(p_info->m_description));
            p_info->m_unk0xf4 = file->m_unk0x14;
            result = 1;
        }

        FreeLoaded(file);
    }

    return result;
}

// FUNCTION: RCRACERS 0x00416eb0
void Script::Run(int p_offset)
{
    unsigned short* code = m_code + p_offset;

    while (code) {
        code = Execute(code, 0);
    }
}

// FUNCTION: RCRACERS 0x00416ee0
Vector3* Script::GetPoint(unsigned int p_reference)
{
    if (!(p_reference & 0x8000)) {
        Assert(SOURCE_FILE, 245, "bad point reference", 1);
    }

    int part = Evaluate(p_reference & 0x7fff);

    if (part) {
        return &g_trackParts.m_parts[part].m_position;
    }

    return &g_tasks.GetTarget()->m_position;
}

// FUNCTION: RCRACERS 0x00416f40
unsigned short* Script::Execute(unsigned short* p_code, unsigned short* p_end)
{
    unsigned short opcode = *p_code++;
    unsigned short* next = p_code + (opcode & 0xf);

    switch (opcode) {
    case 0x13:
        if (Evaluate(p_code[0])) {
            unsigned short* end = m_code + p_code[1];

            while (next && next != end) {
                next = Execute(next, p_end);
            }

            if (next) {
                next = m_code + p_code[2];
            }
        } else {
            next = m_code + p_code[1];
            unsigned short* end = m_code + p_code[2];

            while (next && next != end) {
                next = Execute(next, p_end);
            }
        }
        break;

    case 0x32: {
        int loops = 0;
        p_end = m_code + p_code[1];

        while (1) {
            if (++loops > 500) {
                Assert(SOURCE_FILE, 291, "Invalid state", 1);
            }

            if (!Evaluate(p_code[0])) {
                break;
            }

            unsigned short* start = next;

            while (next) {
                next = Execute(next, p_end);

                if (next == start) {
                    break;
                }
            }
        }

        next = p_end;
        break;
    }

    case 0x22: {
        int value = Evaluate(p_code[0]);
        p_code = m_code + p_code[1];
        int count = *p_code++;
        int other = *p_code++;
        unsigned short* offsets = p_code;
        p_code += count;
        unsigned short* values = p_code;
        p_code += count;
        int i;

        for (i = 0; i < count; i++) {
            if (value == Evaluate(values[i])) {
                next = m_code + offsets[i];
                break;
            }
        }

        if (i == count) {
            next = m_code + other;
        }

        while (next && next != p_code) {
            next = Execute(next, p_code);
        }
        break;
    }

    case 0x40:
        next = p_end;
        break;

    case 0x50:
        return 0;

    case 0x61:
        next = m_code + p_code[0];
        break;

    case 0x71:
        Evaluate(p_code[0]);
        break;

    default:
        Assert(SOURCE_FILE, 364, "", 1);
        break;
    }

    return next;
}

// FUNCTION: RCRACERS 0x00417250
int Script::GetValue(int p_id)
{
    int result = 0;

    switch (p_id) {
    case 100:
        return g_views.m_count;
    case 101:
        return g_views.m_count > 1;
    case 102:
        return m_frames;
    case 103:
        return (m_flags & 1) == 1;
    case 104:
        result = g_route.GetStartPart();
        break;
    }

    return result;
}

// FUNCTION: RCRACERS 0x004172c0
void Script::SetValue(int p_id, int p_value)
{
    switch (p_id) {
    case 103:
        if (p_value) {
            m_flags |= 1;
        } else {
            m_flags &= ~1;
        }
        break;
    case 104:
        g_route.SetStartPart(p_value);
        break;
    }
}

// FUNCTION: RCRACERS 0x00417300
int Script::Call(unsigned short p_opcode, int* p_args)
{
    int result = 0;
    int code = p_opcode & 0xffff;

    switch (code) {
    case 0x6031:
        result = p_args[0];
        break;
    case 0x6023:
        g_trackParts.m_parts[p_args[0]].SetValue(p_args[2], p_args[1]);
        break;
    case 0x6012: {
        TrackPart& object = g_trackParts.m_parts[p_args[0]];
        result = object.GetValue(p_args[1]);
        break;
    }
    case 0x6041:
        g_trackParts.m_parts[p_args[0]].NextFrame();
        break;
    case 0x7030:
        result = 0;
        break;
    case 0x7022:
        ((Vehicle*) g_tasks.GetTarget())->SetValue(p_args[1], p_args[0]);
        break;
    case 0x7011:
        result = ((Vehicle*) g_tasks.GetTarget())->GetValue(p_args[0]);
        break;
    case 0x7041:
        g_tasks.GetTarget()->Unk0x00423120(GetPoint(p_args[0]));
        break;
    case 0x9031: {
        Task* entry = &g_tasks.m_tasks[p_args[0]];
        entry->Start();
        entry->Run();
        break;
    }
    case 0x9023:
        g_tasks.m_tasks[p_args[0]].SetValue(p_args[2], p_args[1]);
        break;

    case 0x9012: {
        Task& object = g_tasks.m_tasks[p_args[0]];
        result = object.GetValue(p_args[1]);
        break;
    }
    case 0x9041:
        g_tasks.m_tasks[p_args[0]].Stop();
        break;
    case 0xa031:
        g_sprites.m_sprites[p_args[0]].NextFrame();
        break;
    case 0xa023:
        g_sprites.m_sprites[p_args[0]].SetValue(p_args[2], p_args[1]);
        break;

    case 0xa012: {
        Sprite& object = g_sprites.m_sprites[p_args[0]];
        result = object.GetValue(p_args[1]);
        break;
    }
    case 0xa042: {
        Sprite& object = g_sprites.m_sprites[p_args[0]];
        object.SetPosition(GetPoint(p_args[1]));
        break;
    }
    case 0xb031:
        g_trackSounds.m_sounds[p_args[0]].Play(0);
        break;
    case 0xb023:
        g_trackSounds.m_sounds[p_args[0]].SetValue(p_args[2], p_args[1]);
        break;

    case 0xb012: {
        TrackSound* object = &g_trackSounds.m_sounds[p_args[0]];
        result = object->GetValue(p_args[1]);
        break;
    }
    case 0xb041:
        g_trackSounds.m_sounds[p_args[0]].Stop();
        break;
    case 0xc022:
        m_variables[p_args[0]] = p_args[1];
        break;
    case 0xc011:
        result = m_variables[p_args[0]];
        break;
    case 0xb052:
        g_trackSounds.m_sounds[p_args[0]].SetPoint(p_args[1]);
        break;

    case 0xd011:
        result = g_track.GetValue(p_args[0]);
        break;
    case 0xe023:
        g_props.m_entries[p_args[0]].SetValue(p_args[2], p_args[1]);
        break;
    case 0xe012: {
        Prop& object = g_props.m_entries[p_args[0]];
        result = object.GetValue(p_args[1]);
        break;
    }
    case 0xd022:
        g_track.SetValue(p_args[1], p_args[0]);
        break;
    case 0xe031:
        g_props.m_entries[p_args[0]].NextFrame();
        break;
    default:
        if ((code & ~0xf) == 0xf050) {
            int count = (code & 0xf) - 1;
            int index = p_args[count];
            int values[15];

            for (int i = 0; i < count; i++) {
                values[i] = p_args[count - 1 - i];
            }

            result = GetScriptFunction(index)(count, values);
        } else if ((code & ~0xf) != 0xf060) {
            Assert(SOURCE_FILE, 708, Format("bad opcode=%04x", p_opcode), 1);
        }
        break;
    case 0xf031: {
        int range = p_args[0];

        if (range > 1) {
            result = g_random.Step() % range;
        }
        break;
    }
    case 0xf022:
        SetValue(p_args[1], p_args[0]);
        break;
    case 0xf011:
        result = GetValue(p_args[0]);
        break;
    }

    return result;
}

// FUNCTION: RCRACERS 0x00417920
int* Script::Operate(unsigned short p_opcode, int* p_stack)
{
    unsigned short code = (unsigned short) p_opcode;

    switch (code & 0xf000) {
    case 0x1000:
        switch (code) {
        default:
            Assert(SOURCE_FILE, 728, Format("bad opcode=%04x", code), 1);
            break;
        case 0x1031:
            *p_stack = !*p_stack;
            break;
        case 0x1021:
            *p_stack = ~*p_stack;
            break;
        case 0x1011:
            *p_stack = -*p_stack;
            break;
        }
        break;

    default: {
        int value = Call(p_opcode, p_stack);
        p_stack += (code & 0xf) - 1;
        *p_stack = value;
        break;
    }

    case 0x5000: {
        int result = 0;
        int index = p_stack[0];
        unsigned short opcode = (unsigned short) p_stack[1];
        p_stack += 2;
        ScriptCollection* collection = (ScriptCollection*) (m_base + m_header->m_collections) + *p_stack;

        if (index == 0) {
            int* member = m_members + collection->m_first;

            for (int i = 0; i < collection->m_count; i++, member++) {
                *p_stack = *member;
                int value = Call(opcode, p_stack);

                if (!result) {
                    result = value;
                }
            }
        } else {
            int i = Evaluate(index);

            if (i >= 0 && i < collection->m_count) {
                *p_stack = m_members[collection->m_first + i];
                result = Call(opcode, p_stack);
            }
        }

        p_stack += (opcode & 0xf) - 1;
        *p_stack = result;
        break;
    }

    case 0x2000:
    case 0x3000:
    case 0x4000: {
        int value = *p_stack++;

        switch (code) {
        case 0x2012:
            *p_stack += value;
            break;
        case 0x2022:
            *p_stack -= value;
            break;
        case 0x2032:
            *p_stack *= value;
            break;
        case 0x2042:
            if (!value) {
                Assert(SOURCE_FILE, 744, "divide by zero", 1);
            }

            *p_stack /= value;
            break;
        case 0x2052:
            *p_stack %= value;
            break;
        case 0x2062:
            *p_stack &= value;
            break;
        case 0x2072:
            *p_stack ^= value;
            break;
        case 0x2082:
            *p_stack |= value;
            break;
        case 0x2092:
            *p_stack <<= value;
            break;
        case 0x20a2:
            *p_stack >>= value;
            break;
        case 0x3012:
            *p_stack = *p_stack < value;
            break;
        case 0x3022:
            *p_stack = *p_stack <= value;
            break;
        case 0x3032:
            *p_stack = *p_stack > value;
            break;
        case 0x3042:
            *p_stack = *p_stack >= value;
            break;
        case 0x3052:
            *p_stack = *p_stack == value;
            break;
        default:
            Assert(SOURCE_FILE, 761, Format("bad opcode=%04x", code), 1);
            break;
        case 0x4022:
            *p_stack = *p_stack || value;
            break;
        case 0x4012:
            *p_stack = *p_stack && value;
            break;
        case 0x3062:
            *p_stack = *p_stack != value;
            break;
        }
        break;
    }
    }

    return p_stack;
}

// FUNCTION: RCRACERS 0x00417e00
int Script::Evaluate(int p_offset)
{
    if (!p_offset) {
        return 0;
    }

    unsigned short* code = (unsigned short*) (m_base + m_header->m_expressions) + p_offset;
    int count = *code++;

    if (!count) {
        return (short) *code;
    }

    unsigned int mask = *code++;
    int stack[32];
    int* top = stack + 32;
    int bit = 1;

    for (int i = 0; i < count; i++, bit <<= 1) {
        unsigned short value = *code++;

        if (mask & bit) {
            top = Operate(value, top);
        } else {
            *--top = (short) value;
        }
    }

    if (top != stack + 31) {
        Assert(SOURCE_FILE, 837, "", 1);
    }

    return *top;
}

// FUNCTION: RCRACERS 0x00417ed0
bool Script::OnMessage(const Message& p_message)
{
    switch (p_message.m_id) {
    case 0x1001:
        // empty functions are folded into one in the original, this one is listed as Messages::OnStep
        return ((Messages*) this)->OnStep(p_message);
    case 0x1002:
        return OnFrame(p_message);
    }

    return false;
}

// FUNCTION: RCRACERS 0x00417f00
bool Script::OnFrame(const Message& p_message)
{
    DoNothing((ModelData*) this);
    g_tasks.RunAll();
    g_trackSounds.Step();
    m_frames++;
    return 0;
}
