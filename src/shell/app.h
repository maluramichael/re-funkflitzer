#ifndef SHELL_APP_H
#define SHELL_APP_H

// APP.CPP of the shell and the screens around it, names invented

#include <windows.h>

#include "shell/window.h"

class TBBuffer;
class TBPalette;

// the state of the program that the message loop uses
struct Application {
    bool Init();                            // 0x401b40
    void SetActive(unsigned char p_active); // 0x4017b0
    void Idle();                            // 0x4017e0
    void RedrawScreen();                    // 0x401760

    HINSTANCE m_instance; // 0x00
    HWND m_window;        // 0x04
    HWND m_frontWindow;   // 0x08, a second window in front of the main one, 0 = none
    int m_active;         // 0x0c
};

class DialogContent {
public:
    virtual void Unk0x00() {}
    virtual void Unk0x04() {}
    virtual void Unk0x08() {}
    virtual void Unk0x0c() {}
    virtual void Unk0x10(int p_unk) {}
};

// an open dialog of the library, not rebuilt yet
// it is a ProgInterface (shell/proginterface.h), app.cpp deletes it as one
struct Dialog {
    int m_unk0x00;
    int m_page;               // 0x04
    int m_unk0x08;
    DialogContent* m_content; // 0x0c
};

extern Application g_app;    // 0x46fb08
extern MainWindow g_mainWin; // 0x4719e8
extern Dialog* g_dialog;     // 0x10dbef0

void __fastcall SaveScreenshot(const char* p_path);         // 0x401750
void CloseDialog();                                         // 0x402c20
void SetDisplayMode();                                      // 0x401ae0
void __fastcall ParseCommandLine(char** p_args);            // 0x402020
void __fastcall AddPath(const char** p_list, char* p_path); // 0x4023e0
int CheckMachine();                                         // 0x402460
int MeasureCdSpeed();                                       // 0x402550
void SetupWindow();                                         // 0x4026e0
void InitToolTips();                                        // 0x402c90
void FreeToolTips();                                        // 0x402d90
void PlayIntro();                                           // 0x404f30

#endif
