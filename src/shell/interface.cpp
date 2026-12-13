// a page of controls: creating its buttons and loading it from a .tbi file
// NO-EH (the original has no unwind tables here)
#define TBITOGGLE_CONSTRUCTOR

#include "shell/proginterface.h"

#include "chaos/gui/button.h"
#include "chaos/misc/error.h"
#include "shell/controls.h"
#include "shell/windowlib.h"

#include <string.h>

void __cdecl Trace(const char* p_format, ...); // 0x4033d0, empty

// the pictures of a page, the result has a virtual Release like LoadedTable
class TBAnim;
TBAnim* __fastcall LoadAnim(const char* p_path, TBAnim* p_anim); // 0x43db20

// the plain button, name from the message; SIZE 0x70
// VTABLE: RCRACERS 0x0046372c
class TBIUserButton : public TBIButton {
public:
    TBIUserButton(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file) {}
};

// GLOBAL: RCRACERS 0x010dd314
int g_lastPage;

// FUNCTION: RCRACERS 0x00440200
TBInterface::TBInterface()
{
    memset(&m_page, 0, sizeof(TBInterface) - 4);
}

// FUNCTION: RCRACERS 0x00440230
TBIButton* TBInterface::CreateButton(int p_type, TBFile* p_file)
{
    switch (p_type) {
    case 0:
        return new TBIUserButton((TBIPage*) this, p_type, p_file);

    case 1:
    case 2:
    case 5:
    case 6:
        return new TBIPushButton((TBIPage*) this, p_type, p_file);

    case 3:
        return new TBIToggleButton((TBIPage*) this, p_type, p_file);

    case 4:
        return new TBIEditButton((TBIPage*) this, p_type, p_file);
    }

    Trace("TBInterface::CreateButton()\nButton type %d is unsupported.", p_type);
    g_lastError = 0xb;
    return 0;
}

// FUNCTION: RCRACERS 0x00440330
const char* TBInterface::GetButtonName(int p_type)
{
    switch (p_type) {
    case 0:
        return "Toolbox: User button";
    case 1:
        return "Toolbox: Default push button";
    case 2:
        return "Toolbox: Animating push button";
    case 5:
        return "Toolbox: AutoRepeat push button";
    case 6:
        return "Toolbox: Rollover push button";
    case 3:
        return "Toolbox: Toggle button";
    case 4:
        return "Toolbox: Edit button";
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004403a0
const char* TBInterface::GetButtonDescription(int p_type)
{
    switch (p_type) {
    case 0:
        return "Toolbox: User button\r\nThis button is simply the default interface button.\r\n"
               "If the process flag is set, this button can be used to show an ambient animation on the interface.\r\n"
               "Each time the mouse button is clicked on a user button, the logic function is called.";
    case 1:
        return "Toolbox: Default push button\r\nThe first frame of animation for the button is drawn until mouse "
               "button 1 is pressed.  The animation for the button is played till the end of the animation is "
               "reached.  As long as the mouse button is down and over the button, this last frame is held.  Once "
               "the button is released, or the mouse is moved off the button, the animation returns to its first "
               "frame.  If the mouse is still over the button when the mouse button is released, the logic function "
               "is called.";
    case 2:
        return "Toolbox: Animating push button\r\nThe first frame of animation for the button is drawn until the "
               "mouse cursor moves over the button.  As long as the mouse is over the button, the animation for the "
               "button is played, looping back to the second frame of the animation.  If mouse button 1 is pressed "
               "while the mouse is over the button, the logic function is called. ";
    case 5:
        return "Toolbox: AutoRepeat push button\r\nThe first frame of animation for the button is drawn until mouse "
               "button 1 is pressed over the button.  The animation for the button will play until the end of the "
               "animation is reached.  If the mouse button is still down and over the button, the logic function "
               "will be called and the animation will start over at the second frame of animation for the button.";
    case 6:
        return "Toolbox: Rollover push button\r\nThe first frame of the animation for the button is drawn until the "
               "mouse moves over the button.  When the mouse is over the button,  the second frame of the animation "
               "is drawn.  If mouse button is pressed while the mouse is over the button, the rest of the animation "
               "is played until the end if reached.  When the end of the animation is reached the logic function is "
               "called.";
    case 3:
        return "Toolbox: Toggle button\r\nA toggle button is one that changes states (on/off) each time it is "
               "pressed.  If the toggle switch is on, the animation plays forwards till the end of the sequence is "
               "reached and then holds this frame.  If the toggle switch is off, the animation playes backwards till "
               "the beginning of the sequence is reached and then hold this frame.\r\n\r\nEach time the animation "
               "reaches either the beginning or ending frames, the logic function is called.";
    case 4:
        return "Toolbox: Edit button\r\nThe edit button create a edit window and allows the system do handle most "
               "of the processing.  However, the edit button does allow a animation to be attached and control over "
               "the color of the edit window.";
    }

    return 0;
}

// FUNCTION: RCRACERS 0x00440410
int TBInterface::Load(const char* p_path, int p_flags)
{
    TBBFile file;
    int complete = 1;

    if (!file.Open(p_path, "rb")) {
        return 0;
    }

    char tag;

    if (!file.FindChunk("ITF:", 0) ||
        !((file.Read(&tag, 1), tag == 'T') && (file.Read(&tag, 1), tag == 'B') || file.FindChunk("ITF:INF:", 0))) {
        g_lastError = 2;
        return 0;
    }

    char title[300];
    int count;

    {
        int value;
        file.Read(&value, 2);
        g_fileVersion = value & 0xffff;
        file.ReadString(title, sizeof(title));
        file.Read(&value, 2);
        count = value & 0xffff;
    }

    if (g_fileVersion > 2003) {
        g_lastError = 12;
        return 0;
    }

    m_pictures = (LoadedTable*) LoadAnim(title, 0);
    g_lastPage += 100;
    m_page = g_lastPage;

    if (g_fileVersion < 2000) {
        file.Seek(count * 2, 1);
    }

    for (int i = count; i; i--) {
        if (g_fileVersion >= 2000 && !file.FindChunk("ITF:BTN:", 0)) {
            break;
        }

        int type;
        file.Read(&type, 2);
        TBIButton* button = CreateButton(type & 0xffff, &file);

        if (!button) {
            return 0;
        }

        button->m_unk0x28 = m_page;
        button->m_flags |= 0x100;
        button->m_file = (TBFile*) this;

        if (!button->m_next && !AddControl(button)) {
            complete = 0;
        }
    }

    if (p_flags & 1) {
        p_flags |= 2;
    }

    TBHotspot* controls = FindControls(g_controlList, m_page, 0);
    int left;
    int top;
    int right;
    int bottom;
    left = top = 0x1e61;
    right = bottom = 0;
    TBHotspot* control;

    for (control = controls; control; control = control->m_nextFound) {
        if (control->m_x < left) {
            left = control->m_x;
        }

        if (control->m_width + control->m_x > right) {
            right = control->m_width + control->m_x;
        }

        if (control->m_y < top) {
            top = control->m_y;
        }

        if (control->m_height + control->m_y > bottom) {
            bottom = control->m_height + control->m_y;
        }
    }

    if (p_flags & 2) {
        for (control = controls; control; control = control->m_nextFound) {
            control->m_x -= left;
            control->m_y -= top;
        }

        right -= left;
        bottom -= top;
        left = 0;
        top = 0;
    }

    m_bounds.m_x = left;
    m_bounds.m_y = top;
    m_bounds.m_width = right - left;
    m_bounds.m_height = bottom - top;

    if (complete) {
        return m_page;
    }

    return 0;
}

// FUNCTION: RCRACERS 0x004406f0
void TBInterface::Clear()
{
    if (m_page) {
        TBHotspot* control = RemoveControl(0, m_page);

        if (control) {
            do {
                TBIButton* button = (TBIButton*) control;
                control = control->m_next;
                delete button;
            } while (control);

            if (m_pictures) {
                ((LoadedTable*) m_pictures)->Release();
            }

            if (m_page == g_lastPage) {
                g_lastPage -= 100;
            }

            memset(&m_page, 0, sizeof(TBInterface) - 4);
        }
    }
}

// FUNCTION: RCRACERS 0x00440750
void TBInterface::SetBuffer(TBBuffer* p_buffer)
{
    for (TBHotspot* control = FindButton(0, m_page); control; control = control->m_next) {
        if (control->m_unk0x28 != m_page) {
            break;
        }

        control->m_surface = p_buffer;
    }

    m_buffer = p_buffer;
}

// SYNTHETIC: RCRACERS 0x00440790
// TBIUserButton::`scalar deleting destructor'
