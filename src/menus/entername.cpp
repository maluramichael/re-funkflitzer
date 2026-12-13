// the dialog that asks for the names of the players
#include "menus/screens.h"

#include "shell/app.h"
#include "shell/controls.h"
#include "shell/myeditbutton.h"
#include "sim/players.h"

#include <string.h>
#include <windows.h>

// more of menus/results.cpp, not rebuilt yet
struct Unk0x010dac60 {
    void Unk0x004304c0(int p_unk); // 0x4304c0
    void Unk0x00430550(int p_unk); // 0x430550

    int m_unk0x00; // 0x00, the number of players
};

extern Unk0x010dac60 g_unk0x010dac60;
extern Profile g_profile;

TBIButton* __fastcall FindButton(int p_id, int p_unk0x28);             // 0x432f00
void RedrawControls(int p_redraw, int p_id, int p_page);               // 0x432fc0
void __fastcall SetEditText(int p_id, char* p_text, int p_maxLength);  // 0x407a30
void __fastcall SetEditColors(int p_id, int p_textColor, int p_backColor, int p_selTextColor, int p_selBackColor,
                              int p_cursorColor);                      // 0x407a80
void __fastcall SetEditMargins(int p_id, int p_marginX, int p_marginY); // 0x407b30
int __fastcall SetEditFlags(int p_id, int p_flags);                    // 0x407af0
void RestoreMenuWindow();                                              // 0x42bb50, not rebuilt yet
int __fastcall OnDifficultyButton(TBIButton* p_button, int p_event);   // 0x42bb80, not rebuilt yet
int __fastcall OnEnterName(int p_id, int p_value);                     // 0x42bb90, not rebuilt yet

void __fastcall SetupNameTaken(TBInterface* p_page);
int __fastcall OnNameTakenButton(TBIButton* p_button, int p_event);
int __fastcall OnNameTaken(int p_id, int p_value);
void __fastcall SetupEnterName(TBInterface* p_page);
int __fastcall OnNameScrollButton(TBIButton* p_button, int p_event);
int __fastcall OnEnterNameButton(TBIButton* p_button, int p_event);

// GLOBAL: RCRACERS 0x010d9144
int g_nameTakenClosed;

// GLOBAL: RCRACERS 0x010d9148
int g_enterNameChoice; // 0x70b = back, 0x70c = take the name

// GLOBAL: RCRACERS 0x010d914c
char g_newName[0x0c];

// GLOBAL: RCRACERS 0x010d9158
int g_enterNamePage;

// GLOBAL: RCRACERS 0x010d915c
int g_newDifficulty;

// GLOBAL: RCRACERS 0x010dac64
int g_profileNumber; // of the player who is entering his name, from 1 on

// FUNCTION: RCRACERS 0x0042b730
void __fastcall SetupNameTaken(TBInterface* p_page)
{
    g_nameTakenClosed = 0;
    SetHandlers(0xb56, 0, OnNameTakenButton, OnNameTaken);
    SetControlFlags(0x201, 0xb56, 0);
}

// FUNCTION: RCRACERS 0x0042b770
int __fastcall OnNameTakenButton(TBIButton* p_button, int p_event)
{
    if (g_nameTakenClosed) {
        CloseDialog();
        return p_event;
    }

    if (p_button->m_frame < p_button->m_frameCount - 1 + p_button->m_firstFrame) {
        p_button->m_frame++;
        p_button->m_redraw++;
        RedrawControls(1, 0xb54, 0);
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x0042b7c0
int __fastcall OnNameTaken(int p_id, int p_value)
{
    if (p_id == 0xb55) {
        g_nameTakenClosed = 1;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042b7e0
void __fastcall SetupEnterName(TBInterface* p_page)
{
    g_enterNamePage = p_page->m_unk0x04;
    ShowWindow(g_mainWin.m_window, SW_HIDE);
    UpdateWindow(g_window);
    g_mainWin.SetStyle(0);
    g_profile.Load(g_profileNumber);
    g_newDifficulty = g_profile.m_difficulty;
    memcpy(g_newName, g_profile.m_name, 11);

    SetEditText(0x711, g_newName, 11);
    SetEditColors(0x711, 0xd, -1, 0xde, 0xd, 0xea);
    SetEditMargins(0x711, 0x19, 0x19);
    SetEditFlags(0x711, 1);

    MyEditButton* edit = (MyEditButton*) FindButton(0x711, 0);

    if (edit) {
        edit->SetFont(1, "edit.tbf");
    }

    SetButtonFrame(0x70a, g_profileNumber - 1);
    SetControlFlags(0x400, 0x70a, 0);
    SetHandlers(0x709, 0, OnNameScrollButton, OnEnterName);
    SetHandlers(0x70e, 0, OnNameScrollButton, OnEnterName);
    SetHandlers(0x70d, 0, OnEnterNameButton, OnEnterName);
    SetHandlers(0x712, 0, OnEnterNameButton, OnEnterName);
    SetHandlers(0x70f, 0, OnDifficultyButton, OnEnterName);
    SetHandlers(0x710, 0, OnDifficultyButton, OnEnterName);

    TBIButton* button = FindButton(0x70f, 0);

    if (button) {
        OnDifficultyButton(button, 0);
    }

    button = FindButton(0x710, 0);

    if (button) {
        OnDifficultyButton(button, 0);
    }

    g_enterNameChoice = 0;
}

// FUNCTION: RCRACERS 0x0042b9b0
int __fastcall OnNameScrollButton(TBIButton* p_button, int p_event)
{
    if (p_button->m_frame < p_button->m_frameCount - 1 + p_button->m_firstFrame) {
        p_button->m_frame++;
        p_button->m_redraw++;
        RedrawControls(1, 0x711, 0);
    }

    return p_event;
}

// runs its animation, then does what was chosen
// FUNCTION: RCRACERS 0x0042b9f0
int __fastcall OnEnterNameButton(TBIButton* p_button, int p_event)
{
    int choice = g_enterNameChoice;

    if (choice) {
        if (p_button->m_frame < p_button->m_frameCount - 1 + p_button->m_firstFrame) {
            p_button->m_frame++;
            p_button->m_redraw++;
            return p_event;
        }

        if (p_button->m_id == 0x70d) {
            switch (choice) {
            case 0x70c:
                g_profile.Read(g_newName);
                g_profile.m_difficulty = g_newDifficulty;

                if (g_profile.Register(g_profileNumber)) {
                    g_profile.Save(g_profileNumber);
                    RestoreMenuWindow();

                    if (g_profileNumber + 1 <= (unsigned int) g_unk0x010dac60.m_unk0x00) {
                        g_profileNumber++;
                        OpenMenu("enter_name.tbi", OnEnterName, (MenuSetup) SetupEnterName, &g_unk0x0046ff80);
                    } else {
                        g_unk0x010dac60.Unk0x00430550(0);
                    }
                } else {
                    OpenDialog("name_taken.tbi", OnNameTaken, (MenuSetup) SetupNameTaken, &g_unk0x0046ff80);
                    RestoreMenuWindow();
                    OpenMenu("enter_name.tbi", OnEnterName, (MenuSetup) SetupEnterName, &g_unk0x0046ff80);
                }
                break;
            case 0x70b:
                RestoreMenuWindow();

                if (g_profileNumber > 1) {
                    g_profileNumber--;
                    OpenMenu("enter_name.tbi", OnEnterName, (MenuSetup) SetupEnterName, &g_unk0x0046ff80);
                } else {
                    g_unk0x010dac60.Unk0x004304c0(0);
                }
                break;
            }
        }
    }

    return p_event;
}
