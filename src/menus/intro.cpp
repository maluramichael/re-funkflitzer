// the logo of the publisher at the start and the animation behind it
#include "menus/screens.h"

// GLOBAL: RCRACERS 0x004686e0
int g_unk0x004686e0 = 0x80;

// GLOBAL: RCRACERS 0x010dac68
int g_animationDone;

// GLOBAL: RCRACERS 0x010dac6c
unsigned char g_animationSkipped;

// GLOBAL: RCRACERS 0x010dac70
int g_animationCountdown;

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

extern int g_unk0x010dbf64; // 0x10dbf64, last key
extern int g_pressedKey;     // 0x10dbf74

void __fastcall DrawAnimation(TBIButton* p_control);
int __fastcall OnAnimation(int p_id, int p_value);
void __fastcall CloseAnimation(unsigned char p_skipped);

// while a key or a mouse button is down the button counts as pressed
// FUNCTION: RCRACERS 0x004306c0
int __fastcall OnIntroButton(TBIButton* p_button, int p_event)
{
    if ((p_event & 1) && (g_unk0x010dbf64 || g_pressedKey || (g_unk0x010dbf50 & 6))) {
        p_event |= 0x300;
    }

    return p_event;
}

// FUNCTION: RCRACERS 0x004306f0
void __fastcall SetupAnimation()
{
    g_animationCountdown = -1;
    g_animationDone = 0;
    g_animationSkipped = 0;
    SetHandlers(0x960, DrawAnimation, OnIntroButton, OnAnimation);
    SetHandlers(0x961, DrawAnimation, OnIntroButton, OnAnimation);
}

// FUNCTION: RCRACERS 0x00430740
void __fastcall DrawAnimation(TBIButton* p_control)
{
    if ((unsigned int) p_control->m_frameCount > 1 && p_control->m_id == 0x961 && !g_animationDone) {
        if (!Wait(-50, 1)) {
            ShowExitDialog(0);
        }

        p_control->m_frame++;

        if ((unsigned int) p_control->m_frame >= (unsigned int) (p_control->m_frameCount + p_control->m_firstFrame)) {
            p_control->m_frame = p_control->m_frameCount + p_control->m_firstFrame - 1;
            g_animationDone = 1;
            g_animationCountdown = 3;
        }
    }

    p_control->Draw();
    p_control->m_redraw++;
}

// FUNCTION: RCRACERS 0x004307c0
int __fastcall OnAnimation(int p_id, int p_value)
{
    switch (p_id) {
    case -2:
        if (g_animationCountdown != -1 && --g_animationCountdown <= 0) {
            CloseAnimation(0);
        }

        break;
    case -1:
    case 0x960:
    case 0x961:
        CloseAnimation(1);
        break;
    }

    return p_value;
}

// FUNCTION: RCRACERS 0x00430810
void __fastcall CloseAnimation(unsigned char p_skipped)
{
    g_animationSkipped = p_skipped;
    CloseDialog();
}

// the name is a guess from its caller, it shows tp_anm.tbi after the intro
// FUNCTION: RCRACERS 0x00430820
unsigned char IsDemo()
{
    g_unk0x004686e0 = 0;
    OpenDialog("tp_anm.tbi", OnAnimation, SetupAnimation, &g_unk0x0046ff80);
    g_unk0x004686e0 = 0x80;
    return g_animationSkipped;
}
