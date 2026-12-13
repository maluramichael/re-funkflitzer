#ifndef MOUSE_H
#define MOUSE_H

// state of the mouse and the keyboard as the window messages leave it, names invented.
// Include it in .cpp files only: every static data member declared here moves the $E numbers
// of the initializers in the including file by one.

#include <windows.h>

class TBBuffer;

// a mouse position, usable wherever Windows wants a POINT
struct MousePoint : public POINT {
// the constructor and destructor give the static members of Mouse their initializers, as in the original
    MousePoint()
    {
        x = 0;
        y = 0;
    }
    ~MousePoint() {}
};

class Mouse {
public:
    static MousePoint m_pressed;  // 0x10dbf40, latest press, release or move outside the window
    static MousePoint m_position; // 0x10dbf20
    static MousePoint m_clicked;  // 0x10dbf88, latest click
};

#define g_mouseX Mouse::m_position.x
#define g_mouseY Mouse::m_position.y
#define g_unk0x010dbf88 Mouse::m_clicked.x
#define g_unk0x010dbf8c Mouse::m_clicked.y

void UpdateInput();                                       // 0x438ee0, once per frame
void ResetMouse();                                        // 0x438fd0
void __fastcall GetMousePos(TBBuffer* p_buffer, int* p_x, int* p_y); // 0x438ff0, relative to p_buffer
void __fastcall ForgetBuffer(TBBuffer* p_buffer);         // 0x4390e0, before p_buffer goes away
bool __fastcall SetMousePos(int p_x, int p_y);            // 0x4391f0, screen coordinates
int SetPointer(int p_pointer, unsigned int p_priority);   // 0x439270
int __fastcall SetCursorShape(HCURSOR p_cursor, int p_priority); // 0x4393a0
void HandleKeyMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x4393e0

#endif
