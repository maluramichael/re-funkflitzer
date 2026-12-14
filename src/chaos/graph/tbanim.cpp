// TBAnim: the animations of the library
// NO-EH (the original has no unwind tables here)
#include "chaos/io/tbresource.h"
#include "chaos/graph/surface.h"
#include "chaos/graph/tbanim.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/misc/error.h"
#include "chaos/misc/memory.h"
#include "chaos/misc/names.h"
#include "chaos/sound/dispatch.h"
#include "shell/menulib.h"
#include "shell/scrollbar.h"
#include "shell/windowlib.h"
#include "util/string.h"

#include <string.h>

extern int g_unk0x010dd0a4; // shell/window.cpp

#define ANIM_TABLES 0x5fc1 // name table with the files of the bitmap tables

inline char ReadChar(TBFile& p_file)
{
    char value;
    p_file.Read(&value, 1);
    return value;
}

inline unsigned short ReadWord(TBFile& p_file)
{
    unsigned short value;
    p_file.Read(&value, 2);
    return value;
}

inline unsigned int ReadDword(TBFile& p_file)
{
    unsigned int value;
    p_file.Read(&value, 4);
    return value;
}

// GLOBAL: RCRACERS 0x0046c1c0
int g_animVersion = 1005; // the newest this library reads

// GLOBAL: RCRACERS 0x0046c1c4
int g_commandSizes[9] = {1, 1, 6, 7, 6, 2, 2, 6, 4}; // words of each command of a frame

// FUNCTION: RCRACERS 0x0043daf0
TBAnim::TBAnim()
{
    memset(&m_buffer, 0, 0x38);
}

// FUNCTION: RCRACERS 0x0043db20
TBAnim* __fastcall LoadAnim(const char* p_path, TBAnim* p_anim)
{
    TBBFile file;
    TBAnim* anim = dynamic_cast<TBAnim*>(FindTBResource(p_path));
    if (anim) {
        anim->AddRef(1);
        return anim;
    }

    if (file.Open(p_path, "rb") && file.FindChunk("ANM:", 0)) {
        if (ReadChar(file) == 'T') {
            if (ReadChar(file) == 'B') {
                int version = (short) ReadWord(file);
                int mapCount = (short) ReadWord(file);
                int frameCount = (short) ReadWord(file);
                int sequenceCount = (short) ReadWord(file);
                unsigned int dataSize;
                if (version >= 1005) {
                    dataSize = ReadDword(file);
                }
                else {
                    dataSize = ReadWord(file);
                }
                if (version > g_animVersion) {
                    g_lastError = 2;
                    return 0;
                }

                char* buffer = (char*) AllocMemory(
                    dataSize + (mapCount + (sequenceCount + frameCount * 3) * 2 + 2) * 2, 1);
                if (buffer) {
                    anim = p_anim;
                    if (!anim && !(anim = new TBAnim)) {
                        FreeMemory(buffer);
                    }
                    else {
                        anim->Register(p_path);
                        anim->m_buffer = buffer;
                        anim->m_remap = mapCount ? (unsigned short*) buffer : 0;
                        buffer += mapCount * 2;
                        anim->m_frames = frameCount ? (AnimFrame*) buffer : 0;
                        buffer += frameCount * 12;
                        anim->m_sequences = sequenceCount ? (AnimSequence*) buffer : 0;
                        unsigned short* data = (unsigned short*) (buffer + sequenceCount * 4 + 4);
                        anim->m_count = mapCount ? mapCount : frameCount;
                        anim->m_yDivisor = anim->m_yFactor = anim->m_xDivisor = anim->m_xFactor = 1;
                        anim->m_width = ReadWord(file);
                        unsigned short height = ReadWord(file);
                        anim->m_sequenceCount = sequenceCount;
                        anim->m_height = height;
                        if (version >= 1002) {
                            file.Seek(6, 1);
                        }

                        unsigned short* map = anim->m_remap;
                        for (; mapCount; mapCount--) {
                            *map++ = ReadWord(file);
                        }

                        int base = 0;
                        int previous = 0;
                        AnimFrame* frame = anim->m_frames;
                        for (; frameCount; frameCount--) {
                            frame->m_x = ReadWord(file);
                            frame->m_y = ReadWord(file);
                            frame->m_width = ReadWord(file);
                            frame->m_height = ReadWord(file);
                            int offset = ReadWord(file);
                            // the offsets are 16 bits and only grow
                            if (offset < previous) {
                                base += 0x10000;
                            }
                            previous = offset;
                            frame->m_commands = data + offset + base;
                            frame++;
                            if (version >= 1002) {
                                file.Seek(2, 1);
                            }
                        }

                        AnimSequence* sequence = anim->m_sequences;
                        for (int n = sequenceCount; n; n--) {
                            sequence->m_start = ReadWord(file);
                            sequence->m_id = ReadWord(file);
                            sequence++;
                        }

                        file.Read(data, dataSize);
                        for (unsigned short* command = data; *command != 1; command += g_commandSizes[*command]) {
                            switch (*command) {
                            case 2:
                                // the mirror flags had another meaning
                                if (version < 1002 && command[5] && command[5] != 3) {
                                    command[5] ^= 3;
                                }
                                break;
                            }
                        }

                        RemoveNames(ANIM_TABLES);
                        int count = anim->m_tableCount = LoadNames(ANIM_TABLES, &file, "TAG:");
                        int last = 0;
                        while (count) {
                            last++;
                            if (GetName(ANIM_TABLES, last)) {
                                count--;
                            }
                        }
                        anim->m_tableCount = last + 1;
                        anim->m_tables = (TBBitmapTable**) AllocMemory(anim->m_tableCount * 4, 1);
                        if (!anim->m_tables) {
                            anim->Release();
                        }
                        else {
                            // the tables lie beside the animation
                            char path[300];
                            CopyString(path, ((TBResource*) anim)->GetPath());
                            char* name = (char*) GetFileName(path);
                            for (int i = 1; i < anim->m_tableCount; i++) {
                                const char* tag = GetName(ANIM_TABLES, i);
                                if (tag) {
                                    CopyString(name, tag);
                                    anim->m_tables[i] = (TBBitmapTable*) LoadBitmapFont(path, g_unk0x010dd0a4);
                                }
                            }
                            RemoveNames(ANIM_TABLES);
                            return anim;
                        }
                    }
                }
            }
        }
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043e030
bool TBAnim::Release()
{
    if (!TBResource::Release()) {
        return false;
    }

    if (m_tables) {
        for (int i = 0; i < m_tableCount; i++) {
            if (m_tables[i]) {
                ((LoadedTable*) m_tables[i])->Release();
            }
        }
        FreeMemory(m_tables);
    }
    FreeMemory(m_buffer);
    delete this;
    return true;
}

// FUNCTION: RCRACERS 0x0043e090
bool TBAnim::Draw(unsigned int p_frame, int p_x, int p_y, int p_flags)
{
    if (p_frame < m_count && m_xDivisor && m_xFactor && m_yDivisor && m_yFactor) {
        unsigned int index = m_remap ? m_remap[p_frame] : p_frame;
        AnimFrame* frame = &m_frames[index];
        int x = (p_flags & 1) ? m_width - frame->m_width - frame->m_x : frame->m_x;
        int y = (p_flags & 2) ? m_height - frame->m_height - frame->m_y : frame->m_y;
        if (m_xDivisor != m_xFactor) {
            x = m_xFactor * x / m_xDivisor;
        }
        if (m_yDivisor != m_yFactor) {
            y = m_yFactor * y / m_yDivisor;
        }
        DrawFrame(frame, x + p_x, y + p_y, p_flags);
        return true;
    }

    return false;
}

// FUNCTION: RCRACERS 0x0043e170
int TBFrameMarkers::GetMarker(int p_frame)
{
    TBAnim* anim = (TBAnim*) this;
    if ((unsigned int) p_frame >= anim->m_count) {
        return -1;
    }

    AnimSequence* sequence = anim->m_sequences;
    if (!sequence) {
        return 0;
    }
    while (sequence->m_id && sequence->m_start != p_frame) {
        sequence++;
    }
    return sequence->m_id;
}

// FUNCTION: RCRACERS 0x0043e1b0
int TBAnim::GetSequenceStart(int p_id)
{
    if (p_id == -1) {
        return m_count;
    }

    AnimSequence* sequence = m_sequences;
    if (!sequence) {
        return 0;
    }
    while (sequence->m_id && sequence->m_id != p_id) {
        sequence++;
    }
    return sequence->m_start;
}

// FUNCTION: RCRACERS 0x0043e200
int TBAnim::GetSequenceLength(int p_id)
{
    if (p_id == -1) {
        return m_count;
    }

    AnimSequence* sequence = m_sequences;
    if (!sequence) {
        return 0;
    }
    while (sequence->m_id && sequence->m_id != p_id) {
        sequence++;
    }
    if (!sequence->m_id) {
        return 0;
    }
    if (sequence[1].m_id) {
        return sequence[1].m_start - sequence->m_start;
    }
    return m_count - sequence->m_start;
}

// FUNCTION: RCRACERS 0x0043e280
bool TBFrameList::GetRect(int p_frame, TBRect* p_rect)
{
    TBAnim* anim = (TBAnim*) this;

    // all of them together
    if (p_frame == 0x1e61) {
        p_rect->m_x = 0;
        p_rect->m_y = 0;
        p_rect->m_width = anim->m_width;
        p_rect->m_height = anim->m_height;
        for (p_frame = 0; (unsigned int) p_frame < anim->m_count; p_frame++) {
            TBRect rect;
            GetRect(p_frame, &rect);

            int x = p_rect->m_x;
            if (rect.m_width + rect.m_x > p_rect->m_width + x) {
                p_rect->m_width = rect.m_width - x + rect.m_x;
            }
            if (rect.m_x < x) {
                p_rect->m_width += x - rect.m_x;
                p_rect->m_x = rect.m_x;
            }

            int y = p_rect->m_y;
            if (rect.m_height + rect.m_y > p_rect->m_height + y) {
                p_rect->m_height = rect.m_height - y + rect.m_y;
            }
            if (rect.m_y < y) {
                p_rect->m_height += y - rect.m_y;
                p_rect->m_y = rect.m_y;
            }
        }
    }
    else {
        if ((unsigned int) p_frame >= anim->m_count) {
            return false;
        }
        int index = anim->m_remap ? anim->m_remap[p_frame] : p_frame;
        AnimFrame* frame = &anim->m_frames[index];
        p_rect->m_x = frame->m_x;
        p_rect->m_y = frame->m_y;
        p_rect->m_width = frame->m_width;
        p_rect->m_height = frame->m_height;
    }

    return true;
}

inline bool IsFilled(unsigned short value)
{
    return (value >> 15) & 1;
}

// FUNCTION: RCRACERS 0x0043e3c0
void TBAnim::DrawFrame(AnimFrame* p_frame, int p_x, int p_y, int p_flags)
{
    TBBuffer* buffer = (TBBuffer*) g_winBuffer;
    int dx;
    int dy;
    int color;
    unsigned int mode;
    if (buffer) {
        for (unsigned short* command = p_frame->m_commands; *command && *command != 1;
             command += g_commandSizes[*command]) {
            short* args = (short*) command;
            switch (*command) {
            case 2: {
                TableImage* image;
                if (m_tables[args[1]] && (image = ((LoadedTable*) m_tables[args[1]])->GetImage(args[2])) != 0) {
                    dx = (p_flags & 1) ? p_frame->m_width - args[3] - image->m_width : args[3];
                    dy = (p_flags & 2) ? p_frame->m_height - image->m_height - args[4] : args[4];
                    if (m_xFactor == m_xDivisor && m_yFactor == m_yDivisor) {
                        DrawImage(image, dx + p_x, dy + p_y, args[5] ^ p_flags);
                    }
                    else {
                        dx = m_xFactor * dx / m_xDivisor;
                        dy = m_yFactor * dy / m_yDivisor;
                        DrawScaled(image, dx + p_x, dy + p_y, m_xFactor * image->m_width / m_xDivisor,
                                   m_yFactor * image->m_height / m_yDivisor, args[5] ^ p_flags);
                    }
                }
                break;
            }
            case 3: {
                TBRect rect(dx + p_x, dy + p_y, args[3], args[4]);
                int filled = IsFilled(command[6]);
                if (filled) {
                    mode = buffer->SetMode(8);
                    color = buffer->SetColor(command[6] & 0x7fff);
                }
                else {
                    mode = buffer->ClearMode(8);
                    color = buffer->SetColor(args[5]);
                }

                rect.m_x = (p_flags & 1) ? p_frame->m_width - args[1] - args[3] : args[1];
                rect.m_y = (p_flags & 2) ? p_frame->m_height - args[2] - args[3] : args[2];
                if (m_xFactor != m_xDivisor || m_yFactor != m_yDivisor) {
                    rect.m_x = m_xFactor * rect.m_x / m_xDivisor;
                    rect.m_y = m_yFactor * rect.m_y / m_yDivisor;
                    // from the scaled position, as the original does it
                    rect.m_width = m_xFactor * rect.m_x / m_xDivisor;
                    rect.m_height = m_yFactor * rect.m_y / m_yDivisor;
                }
                rect.m_x += p_x;
                rect.m_y += p_y;
                DrawRect(&rect);

                if (filled && buffer->m_color != args[5]) {
                    buffer->ClearMode(8);
                    buffer->SetColor(args[5]);
                    DrawRect(&rect);
                }
                buffer->ClearMode(8);
                buffer->SetMode(mode);
                buffer->SetColor(color);
                break;
            }
            case 4: {
                TBRect line(args[1], args[2], args[3], args[4]);
                color = buffer->SetColor(args[5]);
                if (p_flags & 1) {
                    line.m_x = p_frame->m_width - line.m_x;
                    line.m_width = p_frame->m_width - line.m_width;
                }
                if (p_flags & 2) {
                    line.m_y = p_frame->m_height - line.m_y;
                    line.m_height = p_frame->m_height - line.m_height;
                }
                if (m_xFactor != m_xDivisor || m_yFactor != m_yDivisor) {
                    line.m_x = m_xFactor * line.m_x / m_xDivisor;
                    line.m_y = m_yFactor * line.m_y / m_yDivisor;
                    line.m_width = m_xFactor * line.m_width / m_xDivisor;
                    line.m_height = m_yFactor * line.m_height / m_yDivisor;
                }
                line.m_x += p_x;
                line.m_y += p_y;
                line.m_width += p_x;
                line.m_height += p_y;
                DrawLine(&line);
                buffer->SetColor(color);
                break;
            }
            case 5:
                PlaySound(args[1], 1, 0, 0, -1, 0);
                break;
            case 8:
                PlaySound(args[1], args[2], args[3], 0, -1, 0);
                break;
            case 6:
                StopSound(args[1]);
                break;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0043e830
void TBAnim::DrawImage(const TableImage* p_image, int p_x, int p_y, int p_flags)
{
    ((TBBuffer*) g_winBuffer)->DrawImage(p_image, p_x, p_y, p_flags);
}

// FUNCTION: RCRACERS 0x0043e860
void TBAnim::DrawScaled(const TableImage* p_image, int p_x, int p_y, int p_width, int p_height, int p_flags)
{
    ((TBBuffer*) g_winBuffer)->StretchImage(p_image, p_x, p_y, p_width, p_height, p_flags);
}

// FUNCTION: RCRACERS 0x0043e890
void TBAnim::DrawRect(TBRect* p_rect)
{
    ((TBBuffer*) g_winBuffer)->DrawRect(p_rect);
}

// FUNCTION: RCRACERS 0x0043e8b0
void TBAnim::DrawLine(const TBRect* p_line)
{
    ((TBBuffer*) g_winBuffer)->DrawLine(p_line);
}

// FUNCTION: RCRACERS 0x0043e8d0
void TBAnim::StopSound(int p_id)
{
    StopDeviceSound(p_id);
}

// FUNCTION: RCRACERS 0x0043e8e0
int TBAnim::PlaySound(int p_id, int p_priority, int p_flags, int p_pan, int p_volume, int p_frequency)
{
    return PlayDeviceSound(p_id, p_priority, p_flags, p_pan, p_volume, p_frequency);
}
