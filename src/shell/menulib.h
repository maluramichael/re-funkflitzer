#ifndef SHELL_MENULIB_H
#define SHELL_MENULIB_H

// what the menus and the menu bar call and is not rebuilt yet, names invented; kept apart from the
// shared headers, additions there change the code of other files

#include <windows.h>

#include "chaos/graph/palette.h"
#include "menus/tracklist.h"
#include "shell/app.h"

// the file name of a path, the part after the last '\' or ':'
const char* __fastcall GetFileName(const char* p_path);    // 0x43c880
char* __fastcall FindLast(const char* p_text, char p_char); // 0x43c800, 0 = not in it

// p_type: 2 = drawn into the main window, 3 = shown as a dialog
Dialog* __fastcall LoadInterface(const char* p_file, int p_type, MenuHandler p_handler); // 0x409750
void __fastcall RunDialog(Dialog* p_dialog, DLGPROC p_proc, int p_template, int p_x, int p_y); // 0x437390

// an interface drawn into the main window
struct MenuInterface : public Dialog {
    char m_unk0x10[0x0c];
    int m_width;  // 0x1c
    int m_height; // 0x20
};

struct MenuMainWindow : public MainWindow {
    void SetSize(int p_width, int p_height); // 0x40b140
};

class MenuDialogContent : public DialogContent {
public:
    virtual void SetPalette(TBPalette* p_palette); // vtable+0x14
};

struct SystemPalette : public TBPalette {
    void LoadSystem(); // 0x439d90, the 20 colours of Windows
};

#endif
