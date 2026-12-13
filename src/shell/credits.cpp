// the About screen with the scrolling credits

#include <windows.h>
#include <string.h>

#include "chaos/graph/surface.h"
#include "menus/tracklist.h"
#include "sim/track.h"
#include "shell/app.h"
#include "shell/controls.h"
#include "shell/library.h"

// GLOBAL: RCRACERS 0x0046f9c0
DWORD g_scrollInterval;

// GLOBAL: RCRACERS 0x0046f9c4
int g_scrollStep;

// GLOBAL: RCRACERS 0x0046f9c8
DWORD g_creditsEndTime;

// GLOBAL: RCRACERS 0x0046f9cc
int g_firstCreditsString;

// GLOBAL: RCRACERS 0x0046f9d0
int g_lineSpacing;

// GLOBAL: RCRACERS 0x0046f9d4
DWORD g_creditsEndDelay;

// GLOBAL: RCRACERS 0x0046f9d8
DWORD g_lastScrollTime;

// GLOBAL: RCRACERS 0x0046f9dc
TBFont* g_creditsFont;

// GLOBAL: RCRACERS 0x0046f9e0
int g_creditsBackColor;

// GLOBAL: RCRACERS 0x0046f9e4
int g_creditsTextColor;

// GLOBAL: RCRACERS 0x0046f9e8
int g_creditsHeadColor;

// GLOBAL: RCRACERS 0x0046f9ec
int g_creditsScroll;

// GLOBAL: RCRACERS 0x0046f9f0
int g_lastCreditsLine;

// GLOBAL: RCRACERS 0x0046f9f4
int g_creditsPass;

// GLOBAL: RCRACERS 0x0046f9f8
int g_musicBeforeAbout;

// replaces the name if it is in the line
#define EASTER_EGG(name, line)                                                                                         \
    if (!_strcmpi(s, name)) {                                                                                          \
        strncpy(s, line, 0x7f);                                                                                        \
    }

#define KEY_EASTER_EGG(key, name, line)                                                                                \
    if (GetAsyncKeyState(key) && !_strcmpi(s, name)) {                                                                 \
        strncpy(s, line, 0x7f);                                                                                        \
    }

// FUNCTION: RCRACERS 0x004010e0
void __fastcall DrawCredits(TBHotspot* p_control)
{
    g_app.Idle();

    TBRect clip;
    ((TBBuffer*) g_winBuffer)->GetClip(&clip);
    ((TBBuffer*) g_winBuffer)->SetClip(p_control);
    ((TBBuffer*) g_winBuffer)->AddClip(p_control, 0);
    p_control->m_surface->SetMode(8);
    p_control->m_surface->SetColor(g_creditsBackColor);
    p_control->m_surface->DrawRect(p_control);

    int lineHeight = g_creditsFont->GetLineHeight() + g_lineSpacing;
    int line = g_creditsScroll / lineHeight;
    if (line > g_lastCreditsLine) {
        g_lastCreditsLine = 9999;
        g_creditsScroll = -p_control->m_height;
        line = g_creditsScroll / lineHeight;
        g_creditsPass++;
    }

    int end = 0;
    for (int y = line * lineHeight - g_creditsScroll; y < p_control->m_height; y += lineHeight, line++) {
        char text[0x80];
        if (line >= 0 && !end && LoadStringA(g_app.m_instance, g_firstCreditsString + line, text, sizeof(text))) {
            char* s = text;
            if (text[0] == ' ') {
                s++;
                p_control->m_surface->SetColor(g_creditsHeadColor);
            } else {
                p_control->m_surface->SetColor(g_creditsTextColor);
            }

            if (!_strcmpi(s, "<END>")) {
                end = 1;
                g_lastCreditsLine = line;
            } else if (_strcmpi(s, "<BLANK>")) {
                KEY_EASTER_EGG('M', "DAVE MCCLURG", "Hi Mom!")
                KEY_EASTER_EGG('K', "KEVIN RYAN", "Hi Liam, Brendan, Clare, Sean and Kieron!")
                KEY_EASTER_EGG('L', "JON MILNES", "Hi London, luv u!")
                KEY_EASTER_EGG('B', "Brian Hahn", "i love you laurie, ryan and lindsey")
                KEY_EASTER_EGG('P', "Peter Lewis", "Aloha Nuuanu Boys")
                if (g_creditsPass % 5 == 0 || GetAsyncKeyState(VK_CONTROL)) {
                    EASTER_EGG("Glenn Wallace", "Glenn Wallace - dedicated to Alexandra")
                    EASTER_EGG("ANTHONY LEWIS", "Jo, Sam and Alex, Daddy loves his girls")
                    EASTER_EGG("JAMES CAREY", "Allyson, Heather, Sydney, Hi! Grampa Jimbo")
                    EASTER_EGG("KATE ALLEY", "Hi J.T.!")
                    EASTER_EGG("David Aughenbaugh", "Hi Julia Jongla and Mombo! Love, Stinkley")
                    EASTER_EGG("Dave Steele", "Now I can ride my Harley!")
                    EASTER_EGG("Geoff Hampton", "Top of the world, Ma")
                    EASTER_EGG("Kenn Smith", "Thanks Detroit family")
                    EASTER_EGG("Garrett Turner", "I have no recollection!")
                    EASTER_EGG("Aaron Anderson", "Beth Ingram, I Love You")
                    EASTER_EGG("Trevor Lanz", "Mmmmmm chocolate..")
                    EASTER_EGG("John Wolf", "Pure quality since 1993")
                    EASTER_EGG("MICHAEL DESALVO", "Thanks Shawni, I Love You.")
                    EASTER_EGG("VANCE NAEGLE", "In honor of ChrisG")
                    EASTER_EGG("DANNY RUBYONO", "Hi Mom and Dad, I love you.")
                    EASTER_EGG("Richard Gabrielson", "I love Victoria, Carly, Colin and Sierra")
                    EASTER_EGG("Ken Rogers", "Read Books")
                    EASTER_EGG("John Leavens", "Hello Slugo")
                }
                int width = g_creditsFont->GetWidth(s, -1, 1);
                Point at;
                at.y = p_control->m_y + y;
                at.x = p_control->m_x + ((p_control->m_width - width) >> 1);
                g_creditsFont->DrawString(p_control->m_surface, s, at.x, at.y, -1);
            }
        }
    }

    ((TBBuffer*) g_winBuffer)->SetClip(&clip);
}

// FUNCTION: RCRACERS 0x00401680
int __fastcall UpdateCredits(TBHotspot* p_control, int p_value)
{
    DWORD now = GetTickCount();
    if (g_creditsEndTime && now >= g_creditsEndTime + g_creditsEndDelay) {
        p_control->m_flags |= 0x300;
        return p_value;
    }
    if (now - g_lastScrollTime >= g_scrollInterval) {
        g_lastScrollTime = now;
        g_creditsScroll += g_scrollStep;
        p_control->m_redraw = 1;
    }
    return p_value;
}

// FUNCTION: RCRACERS 0x004016f0
int __fastcall OnAboutDialog(int p_id, int p_value)
{
    if (p_id >= 0xce5 && p_id <= 0xce6) {
        if (g_creditsFont) {
            g_creditsFont->Release();
            g_creditsFont = 0;
        }
        CloseDialog();
        PlayMusicTrack(g_musicBeforeAbout);
    }
    return p_value;
}

// FUNCTION: RCRACERS 0x00401730
void ShowAboutDialog()
{
    OpenDialog("About.tbi", OnAboutDialog, (MenuSetup) SetupAbout, &g_unk0x0046ff80);
}
