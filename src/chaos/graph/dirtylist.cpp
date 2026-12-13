// the areas of a buffer that have to be copied to the screen
// NO-EH (the original has no unwind tables here)
#include "chaos/graph/dirtylist.h"
#include "chaos/graph/surface.h"
#include "chaos/graph/tbbuffer.h"
#include "chaos/misc/memory.h"
#include "shell/updates.h"

void __cdecl Trace(const char* p_format, ...); // 0x4033d0, empty

// GLOBAL: RCRACERS 0x010dd0a8
int g_dirtyLineDepth;

// GLOBAL: RCRACERS 0x010dd0ac
int g_dirtyRectCount;

// GLOBAL: RCRACERS 0x010dd0b0
DirtyRect* g_freeDirtyRects;

// FUNCTION: RCRACERS 0x0043eed0
int __fastcall AllocateDirtyRects(int p_count)
{
    if (p_count < 0) {
        return 0;
    }

    if (p_count) {
        DirtyRect* rect = (DirtyRect*) AllocMemory(p_count * sizeof(DirtyRect), 1);

        if (!rect) {
            Trace("TBDirty::Init()\nUnable to allocate %d dirty rectangles.", p_count);
            return 0;
        }

        rect->m_unk0x08 = 2;
        g_dirtyRectCount += p_count;

        int count = p_count;

        while (count--) {
            rect->m_next = g_freeDirtyRects;
            g_freeDirtyRects = rect;
            rect++;
        }
    }

    return g_dirtyRectCount;
}

// FUNCTION: RCRACERS 0x0043ef40
void DirtyList::Add(int p_x, int p_y, int p_width, int p_height, const TBRect* p_clip)
{
    if (m_flags & 0x20) {
        return;
    }

    if (p_clip) {
        if (p_x < p_clip->m_x) {
            p_width += p_x - p_clip->m_x;
            p_x = p_clip->m_x;
        }

        if (p_y < p_clip->m_y) {
            p_height += p_y - p_clip->m_y;
            p_y = p_clip->m_y;
        }

        if (p_x + p_width > p_clip->m_width + p_clip->m_x) {
            p_width = p_clip->m_width - p_x + p_clip->m_x;
        }

        if (p_y + p_height > p_clip->m_height + p_clip->m_y) {
            p_height = p_clip->m_height + p_clip->m_y - p_y;
        }
    }

    if (p_width <= 0 || p_height <= 0) {
        return;
    }

    if (!g_freeDirtyRects && !AllocateDirtyRects(0x492)) {
        return;
    }

    DirtyRect* rect = g_freeDirtyRects;
    g_freeDirtyRects = rect->m_next;
    rect->m_left = p_x;
    rect->m_top = p_y;
    rect->m_right = p_x + p_width;
    rect->m_next = 0;
    rect->m_bottom = p_y + p_height;
    rect->m_area = p_width * p_height;

    if (m_flags & 0x18) {
        DirtyRect* previous = 0;
        DirtyRect* stop = 0;
        DirtyRect* other = m_first;
        DirtyRect* end;

        // walks on from the start of the list until it is back where the last join happened; with a
        // plain "if" the blocks behind the loop come out in another order
        for (; other; other = 0) {
            do {
                end = stop;
                DirtyRect* next = other->m_next;

                if (m_flags & 0x10) {
                    if (rect->m_left >= other->m_left && rect->m_right <= other->m_right) {
                        if (rect->m_top >= other->m_top && rect->m_top < other->m_bottom &&
                            rect->m_bottom >= other->m_bottom) {
                            rect->m_top = other->m_bottom;
                            goto shrunk;
                        }

                        if (rect->m_top < other->m_top && rect->m_bottom > other->m_top &&
                            rect->m_bottom <= other->m_bottom) {
                            rect->m_bottom = other->m_top;
                            goto shrunk;
                        }
                    }
                    else if (rect->m_top >= other->m_top && rect->m_bottom <= other->m_bottom) {
                        if (rect->m_left >= other->m_left && rect->m_left < other->m_right &&
                            rect->m_right >= other->m_right) {
                            rect->m_left = other->m_right;
                            goto shrunk;
                        }

                        if (rect->m_left < other->m_left && rect->m_right > other->m_left &&
                            rect->m_right <= other->m_right) {
                            rect->m_right = other->m_left;
                            goto shrunk;
                        }
                    }

                    goto join;

                shrunk:
                    if (rect->m_left >= rect->m_right || rect->m_top >= rect->m_bottom) {
                        goto discard;
                    }

                    rect->m_area = (rect->m_bottom - rect->m_top) * (rect->m_right - rect->m_left);
                }

            join:
                if (m_flags & 8) {
                    int sum = rect->m_area + other->m_area;
                    int left = other->m_left < rect->m_left ? other->m_left : rect->m_left;
                    int right = other->m_right > rect->m_right ? other->m_right : rect->m_right;
                    int top = other->m_top < rect->m_top ? other->m_top : rect->m_top;
                    int bottom = other->m_bottom > rect->m_bottom ? other->m_bottom : rect->m_bottom;
                    int area = (bottom - top) * (right - left);

                    if ((unsigned int) area <= (unsigned int) (sum + 0x14)) {
                        rect->m_left = left;
                        rect->m_right = right;
                        rect->m_top = top;
                        rect->m_bottom = bottom;
                        rect->m_area = area;
                        m_area -= other->m_area;

                        if (rect->m_left >= rect->m_right || rect->m_top >= rect->m_bottom) {
                            goto invalid;
                        }

                        if (previous) {
                            previous->m_next = next;
                        }
                        else {
                            m_first = next;
                        }

                        end = previous;
                        other->m_next = g_freeDirtyRects;
                        g_freeDirtyRects = other;
                        other = previous;
                        stop = next;
                    }
                }

                previous = other;

                if (next) {
                    other = next;
                } else {
                    if (!end) {
                        break;
                    }

                    other = m_first;
                    previous = 0;
                }
            } while (other != end);
        }
    }

    if (!m_right || m_left > rect->m_left) {
        m_left = rect->m_left;
    }

    if (m_right < rect->m_right) {
        m_right = rect->m_right;
    }

    if (!m_bottom || m_top > rect->m_top) {
        m_top = rect->m_top;
    }

    if (m_bottom < rect->m_bottom) {
        m_bottom = rect->m_bottom;
    }

    m_area += rect->m_area;
    rect->m_next = m_first;
    m_first = rect;
    return;

discard:
    rect->m_next = g_freeDirtyRects;
    g_freeDirtyRects = rect;
    return;

invalid:
    Trace("TBDirty::Add()\nInternal error, created an invalid dirty rectangle!");
    rect->m_next = g_freeDirtyRects;
    g_freeDirtyRects = rect;
}

// FUNCTION: RCRACERS 0x0043f2b0
void DirtyList::AddLine(const TBRect* p_line, const TBRect* p_clip)
{
    if (m_flags & 0x20) {
        return;
    }

    int left;
    int right;
    int top;
    int bottom;

    int x0 = p_line->m_x;
    int x1 = p_line->m_width;

    if (x0 < x1) {
        left = x0;
        right = x1;
    }
    else {
        left = x1;
        right = x0;
    }

    int y0 = p_line->m_y;
    int y1 = p_line->m_height;

    if (y0 < y1) {
        top = y0;
        bottom = y1;
    }
    else {
        top = y1;
        bottom = y0;
    }

    int steep = right - left < bottom - top;
    left -= steep;
    right += steep;
    top -= !steep;
    bottom += !steep;

    int width = right - left + 1;
    int height = bottom - top + 1;

    if (width > 16 && height > 16 && g_dirtyLineDepth < 2) {
        g_dirtyLineDepth++;

        int endX = p_line->m_width;
        int startX = p_line->m_x;
        int startY = p_line->m_y;
        int endY = p_line->m_height;
        int middleX = (endX - startX) / 2 + startX;
        int middleY = (endY - startY) / 2 + startY;

        TBRect part;
        part.m_x = startX;
        part.m_y = startY;
        part.m_width = middleX;
        part.m_height = middleY;
        AddLine(&part, p_clip);

        part.m_x = middleX;
        part.m_y = middleY;
        part.m_width = endX;
        part.m_height = endY;
        AddLine(&part, p_clip);

        part.m_x = (startX - middleX) / 4 + middleX;
        part.m_width = middleX + (endX - middleX) / 4;
        part.m_y = (startY - middleY) / 4 + middleY;
        part.m_height = middleY + (endY - middleY) / 4;
        AddLine(&part, p_clip);

        g_dirtyLineDepth--;
    }
    else {
        Add(left, top, width, height, p_clip);
    }
}

// FUNCTION: RCRACERS 0x0043f460
void PendingUpdates::Show(void* p_buffer)
{
    DirtyList* list = (DirtyList*) this;
    TBRect clip;
    TBRect rect;
    unsigned int mode;
    unsigned int flags;

    if (list->m_first) {
        if (!p_buffer) {
            p_buffer = g_winBuffer;
        }

        TBBuffer* target = (TBBuffer*) p_buffer;

        if (list->m_flags & 4) {
            mode = target->ClearMode(8);
            target->GetClip(&clip);
            target->SetClip(0, 0, target->m_width, target->m_height);

            if (target->m_updates) {
                flags = target->m_updates->m_flags & ~3;
                target->m_updates->m_flags = flags & 0x1c | 0x21;
            }
        }

        target->Lock(1);

        DirtyRect* next;

        for (DirtyRect* dirty = list->m_first; dirty; dirty = next) {
            next = dirty->m_next;
            int left = dirty->m_left;
            int top = dirty->m_top;
            int right = dirty->m_right;
            int bottom = dirty->m_bottom;
            rect.m_x = left;
            rect.m_y = top;
            rect.m_width = right - left;
            rect.m_height = bottom - top;

            if (list->m_flags & 4) {
                target->DrawRect(&rect);
            }

            target->Show(&rect);
        }

        target->Unlock(1);

        if (list->m_flags & 4) {
            target->SetMode(mode);
            target->SetClip(&clip);

            if (target->m_updates) {
                target->m_updates->m_flags = flags & 0x3c | 1;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0043f590
void UpdateList::Clear()
{
    DirtyList* list = (DirtyList*) this;
    DirtyRect* last;

    for (last = list->m_first; last; last = last->m_next) {
        if (!last->m_next) {
            break;
        }
    }

    if (last) {
        last->m_next = g_freeDirtyRects;
        g_freeDirtyRects = list->m_first;
        list->m_first = 0;
    }

    list->m_area = 0;
    list->m_left = list->m_right = list->m_top = list->m_bottom = 0;
}
