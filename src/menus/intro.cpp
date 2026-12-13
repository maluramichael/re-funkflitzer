// the logo of the publisher at the start
#include "menus/screens.h"

// GLOBAL: RCRACERS 0x004686e0
int g_unk0x004686e0 = 0x80;

// GLOBAL: RCRACERS 0x010dac50
int g_introDone;

// GLOBAL: RCRACERS 0x010dac54
int g_introCountdown;

// GLOBAL: RCRACERS 0x010dac58
unsigned char g_introSkipped;

int __fastcall OnIntroButton(TBIButton* p_button, int p_event); // 0x4306c0

void __fastcall DrawIntro(TBIButton* p_control);
int __fastcall OnIntro(int p_id, int p_value);
void __fastcall CloseIntro(unsigned char p_skipped);

// FUNCTION: RCRACERS 0x0042fd10
void __fastcall SetupIntro()
{
    g_introCountdown = -1;
    g_introDone = 0;
    g_introSkipped = 0;
    SetHandlers(0xbb8, DrawIntro, OnIntroButton, OnIntro);
    SetHandlers(0xbb9, DrawIntro, OnIntroButton, OnIntro);
}

// FUNCTION: RCRACERS 0x0042fd60
void __fastcall DrawIntro(TBIButton* p_control)
{
    p_control->Draw();
    p_control->m_redraw++;

    if (p_control->m_id == 0xbb9 && (unsigned int) p_control->m_frameCount > 1 && !g_introDone) {
        if (!Wait(-50, 1)) {
            ShowExitDialog(0);
        }

        p_control->m_frame++;

        if ((unsigned int) p_control->m_frame >= (unsigned int) (p_control->m_frameCount + p_control->m_firstFrame)) {
            p_control->m_frame = p_control->m_frameCount + p_control->m_firstFrame - 1;
            g_introDone = 1;
            g_introCountdown = 3;
        }
    }
}

// FUNCTION: RCRACERS 0x0042fdd0
int __fastcall OnIntro(int p_id, int p_value)
{
    switch (p_id) {
    case -2:
        if (g_introCountdown != -1 && --g_introCountdown <= 0) {
            CloseIntro(0);
        }

        break;
    case -1:
    case 0xbb8:
    case 0xbb9:
        CloseIntro(1);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x0042fe20
void __fastcall CloseIntro(unsigned char p_skipped)
{
    g_introSkipped = p_skipped;
    CloseDialog();
}

// FUNCTION: RCRACERS 0x0042fe30
unsigned char __fastcall ShowIntro()
{
    g_unk0x004686e0 = 0;
    OpenDialog("sierra.tbi", OnIntro, SetupIntro, &g_unk0x0046ff80);
    g_unk0x004686e0 = 0x80;
    StopAllSounds();
    return g_introSkipped;
}
