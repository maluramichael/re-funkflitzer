// the dialog that asks whether to leave the game, and the two ways out on an error
#include "menus/screens.h"

#include "shell/app.h"
#include "shell/library.h"
#include "shell/windowlib.h"

#include <windows.h>

#include <stdlib.h>

extern HWND g_window; // 0x10dbefc

void ShutdownApp(); // 0x4019e0

// GLOBAL: RCRACERS 0x00463470
extern const int g_unk0x00463470[3] = {0x70f, 0x710, 0};

extern int g_enterNameChoice; // 0x010d9148, shared

extern int g_newDifficulty; // defined in entername.cpp

// 1 = yes, 2 = no
// GLOBAL: RCRACERS 0x010d9160
int g_exitChoice;

// GLOBAL: RCRACERS 0x010dca14
int g_unk0x010dca14;

int __fastcall AnimateExitDialog(TBIButton* p_button, int p_event);
int __fastcall OnExitDialog(int p_id, int p_value);

// FUNCTION: RCRACERS 0x0042bb50
void __fastcall HideMainWindow()
{
    ShowWindow(g_mainWin.m_window, SW_HIDE);
    UpdateWindow(g_window);
    g_mainWin.SetStyle(WS_DLGFRAME);
}

// FUNCTION: RCRACERS 0x0042bb80
int __fastcall OnDifficultyButton(TBIButton* p_button, int p_event)
{
    return OnChoice(p_button, p_event, g_unk0x00463470, &g_newDifficulty);
}

// FUNCTION: RCRACERS 0x0042bb90
int __fastcall OnEnterName(int p_id, int p_value)
{
    if (p_id >= 0x70b && p_id <= 0x70c) {
        g_enterNameChoice = p_id;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042bbb0
void __fastcall SetupExitDialog()
{
    g_exitChoice = 0;
    SetHandlers(0x200b, 0, AnimateExitDialog, OnExitDialog);
    SetControlFlags(0x201, 0x200b, 0);
}

// runs the animation forward while the dialog is open and back once an answer is given
// FUNCTION: RCRACERS 0x0042bbf0
int __fastcall AnimateExitDialog(TBIButton* p_button, int p_event)
{
    if (g_exitChoice != 0) {
        if (g_exitChoice == 1) {
            if (p_button->m_frame > p_button->m_firstFrame) {
                p_button->m_frame--;
                p_button->m_redraw++;
                RedrawControls(1, 0x2008, 0);
                return p_event;
            }

            ExitWithoutStart();
        }

        CloseDialog();
    } else if (p_button->m_frame < p_button->m_firstFrame + p_button->m_frameCount - 1) {
        p_button->m_frame++;
        p_button->m_redraw++;
        RedrawControls(1, 0x2008, 0);
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042bc50
int __fastcall OnExitDialog(int p_id, int p_value)
{
    switch (p_id) {
    case 0x2009:
        g_exitChoice = 1;
        break;
    case 0x200a:
        g_exitChoice = 2;
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042bc80
void __fastcall ShowExitDialog(int p_unused)
{
    g_unk0x010dca14 = p_unused;
    OpenDialog("exit_rc.tbi", OnExitDialog, SetupExitDialog, &g_unk0x0046ff80);
}

// FUNCTION: RCRACERS 0x0042bca0
void ExitWithoutStart()
{
    ShutdownApp();
    exit(0);
}

// FUNCTION: RCRACERS 0x0042bcb0
void FatalError()
{
    ShutdownApp();
    MessageBoxA(0, "Ein schwerer interner Fehler ist aufgetreten. Das Programm wurde beendet.", "Schwerer Fehler",
                MB_ICONHAND);
    abort();
}
