// The entry point of the program.

#include <windows.h>

#include "shell/menulib.h"

// GLOBAL: RCRACERS 0x010dc7b8
char g_programPath[300]; // the folder of the program after the start

// GLOBAL: RCRACERS 0x010dc8e4
char g_unk0x010dc8e4[300]; // the folder of drive 0 at the start

extern HWND g_window;        // 0x10dbefc
extern HINSTANCE g_instance; // 0x10dca10
extern int g_unk0x010dc7b4;  // how the window is to be shown
extern int g_unk0x010dca14;  // exit code

void RunApp();                                          // 0x402770
void ExitWithoutStart();                                // 0x42bca0
void FatalError();                                      // 0x42bcb0
char* CopyString(char* p_dest, const char* p_source);   // 0x43c600
void __fastcall GetDirectory(int p_drive, char* p_path); // 0x440850
int ChangeDirectory(const char* p_path);                // 0x4407b0
int __fastcall SplitCommandLine(char* p_commandLine);   // 0x43ad20

// FUNCTION: RCRACERS 0x0043aa40
int WINAPI WinMain(HINSTANCE p_instance, HINSTANCE p_previous, LPSTR p_commandLine, int p_show)
{
    if (p_instance) {
        g_instance = p_instance;

        STARTUPINFOA info;
        GetStartupInfoA(&info);
        g_unk0x010dc7b4 = info.wShowWindow;

        GetModuleFileNameA(g_instance, g_programPath, sizeof(g_programPath));
        CopyString(FindLast(g_programPath, '\\'), 0);
        GetDirectory(0, g_unk0x010dc8e4);
        ChangeDirectory(g_programPath);
        SplitCommandLine(p_commandLine);
        RunApp();

        if (g_window) {
            DestroyWindow(g_window);
        }
        ExitWithoutStart();
        return g_unk0x010dca14;
    }

    FatalError();
    return g_unk0x010dca14;
}
