// TBBitmapTable as a resource, and the text of a box in a bitmap font
// NO-EH (the original has no unwind tables here)
#define TBBITMAPTABLE_RESOURCE // see chaos/graph/bmtable.h
#define TBRECT_PLAIN           // see chaos/gui/button.h
#include "chaos/io/tbresource.h"
#include "chaos/graph/bmtable.h"
#include "chaos/graph/surface.h"
#include "chaos/misc/error.h"
#include "chaos/misc/memory.h"
#include "shell/myeditbutton.h"
#include "shell/windowlib.h"

#include <string.h>

// the fifth virtual of the text controls; kept apart, one more virtual changes other code
class TBBitmapTextLine : public TBBitmapTextControl {
public:
    virtual void DrawString(const char* p_text, int p_x, int p_y, int p_length); // vtable+0x10
};

// FUNCTION: RCRACERS 0x0043e910
int TBBitmapTextControl::GetWidth(const char* p_text, int p_length)
{
    if (p_text && *p_text && m_font && p_length) {
        // own cursor: the original reads the text anew after the check above
        const char* text = p_text;
        int width = 0;
        while (1) {
            if (p_length) {
            // a '&' underlines the next character and takes no room
            if (!(m_flags & 0x40) || *text != '&' || text[1] == '&') {
                TableImage* image;
                if ((unsigned char) *text < ((TBBitmapTable*) m_font)->m_count &&
                    (image = ((LoadedTable*) m_font)->GetImage((unsigned char) *text)) != 0) {
                    width += image->m_width;
                }
            }
                text++;
                p_length--;
                if (*text) {
                    continue;
                }
            }
            break;
        }
        return width;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043e980
int TBBitmapTextControl::GetHeight(const char* p_text, int p_length)
{
    if (p_text && *p_text && m_font && p_length) {
        if (!((TBBitmapTable*) m_font)->m_count) {
            ((LoadedTable*) m_font)->GetImage(0);
        }
        int height = 0;
        for (int i = 0; i < ((TBBitmapTable*) m_font)->m_count; i++) {
            TableImage* image = ((LoadedTable*) m_font)->GetImage(i);
            if (image && height < image->m_height) {
                height = image->m_height;
            }
        }
        return height;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x0043e9f0
void TBBitmapTextLine::DrawString(const char* p_text, int p_x, int p_y, int p_length)
{
    if (p_text && *p_text && m_font && p_length) {
        for (;;) {
            if (!p_length) {
                break;
            }
            if ((m_flags & 0x40) && *p_text == '&') {
                TableImage* letter = ((LoadedTable*) m_font)->GetImage((unsigned char) p_text[1]);
                TableImage* underline = ((LoadedTable*) m_font)->GetImage('_');
                if (letter && underline && p_text[1] != '&') {
                    RECT clip;
                    ((TBBuffer*) g_winBuffer)->GetClipEdges(&clip);
                    RECT rect = clip;
                    rect.right = letter->m_width + p_x;
                    if (letter->m_width <= underline->m_width - 2) {
                        rect.right++;
                    }
                    if (rect.right >= rect.left) {
                        ((TBBuffer*) g_winBuffer)->SetClipEdges(&rect);
                        ((TBBuffer*) g_winBuffer)
                            ->DrawImage(underline, (letter->m_width <= underline->m_width - 2) ? p_x - 1 : p_x, p_y, 0);
                        ((TBBuffer*) g_winBuffer)->SetClipEdges(&clip);
                    }
                }
                p_text++;
                p_length--;
            }

            TableImage* image = ((LoadedTable*) m_font)->GetImage((unsigned char) *p_text);
            if (image) {
                ((TBBuffer*) g_winBuffer)->DrawImage(image, p_x, p_y, 0);
                p_x += image->m_width;
            }
            p_text++;
            p_length--;
            if (!*p_text) {
                break;
            }
        }
    }
}

// FUNCTION: RCRACERS 0x0043eb80
TBBitmapTable::TBBitmapTable()
{
    memset(&m_file, 0, 0x28);
}

// FUNCTION: RCRACERS 0x0043ebb0
TBBitmapFont* __fastcall LoadBitmapFont(const char* p_name, int p_flags)
{
    TBBitmapTable* table = dynamic_cast<TBBitmapTable*>(FindTBResource(p_name));
    if (table) {
        table->AddRef(1);
        return (TBBitmapFont*) table;
    }

    table = new TBBitmapTable;
    if (!table) {
        return 0;
    }

    table->Register(p_name);
    table->m_flags = p_flags;
    if (!(p_flags & 1)) {
        p_flags &= ~0x100;
    }
    if (p_flags & 0x100) {
        table->m_file = new TBBFile;
        if (!table->m_file->Open(p_name, "rb")) {
            table->Release();
            return 0;
        }
    }
    if (p_flags & 0x80) {
        ((LoadedTable*) table)->GetImage(-2);
        if (!table->m_count) {
            table->Release();
            return 0;
        }
    }
    if (p_flags & 2) {
        ((LoadedTable*) table)->GetImage(-1);
    }
    return (TBBitmapFont*) table;
}

// FUNCTION: RCRACERS 0x0043ec90
bool TBBitmapTable::Release()
{
    if (!TBResource::Release()) {
        return false;
    }

    if (m_file) {
        delete m_file;
    }
    ((TBBitmapTable*) this)->FreeImages(-1);
    if (m_palette) {
        delete m_palette;
    }
    FreeMemory(m_colorMap);
    FreeMemory(m_offsets);
    FreeMemory(m_relations);
    FreeMemory(m_images);
    delete this;
    return true;
}

// FUNCTION: RCRACERS 0x0043ed10
TableImage* LoadedTable::GetImage(int p_index)
{
    TBBitmapTable* table = (TBBitmapTable*) this;
    if ((unsigned int) p_index >= (unsigned int) table->m_count || !table->m_images ||
        !table->m_images[p_index].m_bits) {
        const char* name = ((TBResource*) this)->GetPath();
        if (!name) {
            g_lastError = 1;
            return 0;
        }

        if (!table->m_count) {
            int headerOnly = ((table->m_flags & 1) && p_index != -1) ? 1 : 0;
            g_lastError = 0;
            for (int format = 0; g_lastError != 8 && g_lastError != 1; format++) {
                switch (format) {
                case 0:
                    table->Load(name, headerOnly);
                    break;
                case 1:
                    table->LoadBmp(name);
                    break;
                default:
                    return 0;
                }
                if (table->m_count) {
                    break;
                }
            }
            if (!table->m_count) {
                return 0;
            }
        }

        if (p_index == -1) {
            for (int i = 0; i < table->m_count; i++) {
                table->LoadFrame(name, i);
            }
        }
        if ((unsigned int) p_index >= (unsigned int) table->m_count) {
            return 0;
        }
        table->LoadFrame(name, p_index);
        return &table->m_images[p_index];
    }

    return &table->m_images[p_index];
}
