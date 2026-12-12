#include "chaos/common.h"

#include <stdio.h>
#include <windows.h>

// GLOBAL: RCRACERS 0x010f4d8c
char g_formatBuffer[0x100];

// GLOBAL: RCRACERS 0x010f4e8c
void (*g_exitHandler)();

// FUNCTION: RCRACERS 0x0044de70
char* __cdecl Format(const char* p_format, ...)
{
    va_list args;
    va_start(args, p_format);
    vsprintf(g_formatBuffer, p_format, args);
    return g_formatBuffer;
}

// FUNCTION: RCRACERS 0x0044de90
void Assert(const char* p_file, int p_line, const char* p_message, unsigned char p_fatal)
{
    char text[256];

    if (p_fatal) {
        sprintf(text, "FATAL: %s @ %d\n\nRetry to Break", p_file, p_line);

        if (MessageBoxA(NULL, p_message, text,
                        MB_SETFOREGROUND | MB_TASKMODAL | MB_ICONERROR | MB_RETRYCANCEL) == IDRETRY) {
            DebugBreak();
        }
        else {
            Exit(1);
        }
    }
    else {
        sprintf(text, "WARNING: %s @ %d\r\n  ", p_file, p_line);
        MessageBoxA(NULL, p_message, text, MB_SETFOREGROUND | MB_TASKMODAL | MB_ICONINFORMATION);
    }
}

// FUNCTION: RCRACERS 0x0044df30
void SetExitHandler(void (*p_handler)())
{
    g_exitHandler = p_handler;
}

// FUNCTION: RCRACERS 0x0044df40
void Exit(int p_code)
{
    if (g_exitHandler) {
        g_exitHandler();
    }

    ExitProcess(p_code);
}
