// the cheats, typed during a race
#include "sim/messages.h"
#include "sim/race.h"

#include <ctype.h>
#include <stdio.h>

int StartSound(int p_sound, const void* p_params); // 0x40cc80

// GLOBAL: RCRACERS 0x0046a588
char* g_cheatCodes[11] = {"MONEY", "WIN", "BOUNCY", "STICKY", "SLIPPERY", "TURBO",
                          "WAR", "GHOST", "HITME", "MOON", "HEAVY"};

// how much of each code is typed
// GLOBAL: RCRACERS 0x010d9060
int g_cheatCount[11];

// GLOBAL: RCRACERS 0x010d908c
char g_cheatText[0x100];

// FUNCTION: RCRACERS 0x00427b60
void Cheats::Clear()
{
    for (int i = 0; i < 11; i++) {
        m_flags &= ~(1 << i);
        g_cheatCount[i] = 0;
    }
}

// FUNCTION: RCRACERS 0x00427b90
void Cheats::Type(int p_key)
{
    int key = toupper(p_key);

    for (int i = 0; i < 11; i++) {
        if (key == g_cheatCodes[i][g_cheatCount[i]]) {
            g_cheatCount[i]++;
        } else {
            g_cheatCount[i] = 0;
        }

        if (!g_cheatCodes[i][g_cheatCount[i]]) {
            unsigned int bit = 1 << i;

            if ((m_flags & bit) == bit) {
                m_flags &= ~bit;
                StartSound(0xbc7, 0);
                sprintf(g_cheatText, "%s deaktiviert", g_cheatCodes[i]);
            } else {
                m_flags |= bit;
                StartSound(0xbc6, 0);
                sprintf(g_cheatText, "%s aktiviert", g_cheatCodes[i]);
            }

            g_messages.Show(g_cheatText, 180);
            g_cheatCount[i] = 0;
        }
    }
}
