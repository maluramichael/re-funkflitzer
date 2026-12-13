// the text line shown over the race view
#include "chaos/graph/font.h"
#include "chaos/graph/palette.h"
#include "chaos/misc/frameclock.h"
#include "sim/messages.h"

#include <string.h>

extern FrameClock g_raceClock;
extern Font g_font;
extern Font g_smallFont;
// race.h would bring in windows.h and its DrawText macro
class Race;
extern Race g_race; // its first member m_mode is 4 in the demo

// GLOBAL: RCRACERS 0x010d2978
Messages g_messages;

// SYNTHETIC: RCRACERS 0x00414cf0
// $E2

// SYNTHETIC: RCRACERS 0x00414d00
// $E1

// GLOBAL: RCRACERS 0x010d2980
unsigned int g_messageEnd;

// GLOBAL: RCRACERS 0x010d2984
char g_messageText[0x50];

// GLOBAL: RCRACERS 0x010d29d4
unsigned char g_messageShown;

// FUNCTION: RCRACERS 0x00414d20
void Messages::Hide()
{
    g_messageShown = 0;
}

// FUNCTION: RCRACERS 0x00414d30
void Messages::Print(const char* p_text, int p_x, int p_y, int p_color, Font* p_font)
{
    int height = p_font->m_data->m_height;
    int width = p_font->GetTextWidth((const unsigned char*) p_text);
    Point position;

    if (!p_x) {
        position.x = (g_screen.m_first.m_width - width) >> 1;
    } else if (p_x < 0) {
        position.x = g_screen.m_first.m_width - width + p_x;
    } else {
        position.x = p_x;
    }

    if (!p_y) {
        position.y = (g_screen.m_first.m_height - height) >> 1;
    } else if (p_y < 0) {
        position.y = g_screen.m_first.m_height - height + p_y;
    } else {
        position.y = p_y;
    }

    p_font->DrawText(&position, p_text, p_color);
}

// FUNCTION: RCRACERS 0x00414dc0
void Messages::Show(const char* p_text, int p_duration)
{
    g_messageShown = 1;
    g_messageEnd = g_raceClock.m_frames + p_duration;
    strncpy(g_messageText, p_text, sizeof(g_messageText));
}

// FUNCTION: RCRACERS 0x00414df0
bool Messages::OnMessage(const Message& p_message)
{
    switch (p_message.m_id) {
    case 0x1002:
        return OnStep(p_message);
    case 0x1003:
        return OnDraw(&p_message);
    }

    return false;
}

// FUNCTION: RCRACERS 0x00414e20
bool Messages::OnStep(const Message& p_message)
{
    return 0;
}

// FUNCTION: RCRACERS 0x00414e30
bool Messages::OnDraw(const Message* p_message)
{
    if (g_messageShown) {
        if ((unsigned char) (g_raceClock.m_frames >> 4) & 1) {
            Print(g_messageText, 0, 100, g_fixedColorIndex[16], &g_font);
        }

        if (g_raceClock.m_frames >= g_messageEnd) {
            g_messageShown = 0;
        }
    }

    if (*(const int*) &g_race == 4 && ((unsigned char) (g_raceClock.m_frames >> 4) & 1)) {
        g_messages.Print("DEMO-MODUS - Dr\xfc" "cken Sie eine Taste, um die Demo abzubrechen.", 0, -1,
                         g_fixedColorIndex[16], &g_smallFont);
    }

    return 0;
}
