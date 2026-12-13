#ifndef SHELL_WINDOW_H
#define SHELL_WINDOW_H

// the main window of the program, names invented

#include <windows.h>

#include "chaos/gui/button.h"

class TBBuffer;
class TBWinBuffer;

// a frame window with a menu and a child window that shows the buffer, SIZE 0x5c
struct MainWindow {
    MainWindow();  // 0x40a250
    ~MainWindow(); // 0x40a2b0

    void Open(int p_depth);                                // 0x40a2f0, creates both windows
    int SetColorDepth(int p_depth);                        // 0x40a520, 0 = keep, (re)creates the buffer
    void Update(int p_hideMenu);                           // 0x40a780, shows the menu under the mouse
    void GetPlacement(HWND p_window, RECT* p_rect);        // 0x40a9b0, p_rect 0 = move the window there
    void SetTitle(const char* p_title);                    // 0x40ae00
    int SetWallpaper(const char* p_name, int p_index);     // 0x40ae50, p_name 0 = none
    int SetStyle(int p_style);                             // 0x40af50, of the fixed mode
    int SetWindowStyle(int p_style);                       // 0x40afa0, of the windowed mode
    int SetFlags(int p_flags);                             // 0x40aff0
    void SetMode(int p_mode);                              // 0x40b020
    int SetFixedSize(int p_width, int p_height);           // 0x40b140
    LRESULT OnViewMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam);  // 0x40b210
    LRESULT OnFrameMessage(HWND p_window, UINT p_message, WPARAM p_wParam, LPARAM p_lParam); // 0x40b720

    HWND m_window;          // 0x00, the child window
    TBRect m_bounds;        // 0x04, of the frame window
    int m_menuHidden;       // 0x14, -1 = never shown, 1 = shown over the maximized window
    int m_maximized;        // 0x18
    int m_stretched;        // 0x1c, maximized from the child window
    int m_depth;            // 0x20, bits per pixel
    int m_bufferWidth;      // 0x24
    int m_bufferHeight;     // 0x28
    int m_unk0x2c;          // 0x2c, 1 = leaves the messages alone
    TBWinBuffer* m_wallpaper; // 0x30, tiled behind the child window
    int m_flags;            // 0x34, 1 = sizing border, 2 = caption drags, 4 = keeps the menu, 8 = disables it
    int m_mode;             // 0x38, 0 = windowed, 1 = fixed size, 2 = full screen
    int m_updates;          // 0x3c, above 0 while the menu is switched
    int m_windowStyle;      // 0x40
    int m_fixedStyle;       // 0x44
    int m_fixedWidth;       // 0x48
    int m_fixedHeight;      // 0x4c
    int m_minWidth;         // 0x50
    int m_minHeight;        // 0x54
    TBBuffer* m_buffer;     // 0x58, what is drawn into the window
};

#endif
