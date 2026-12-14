// the names of the keys and inputs in the language of the game
#include "menus/widgets.h"

#include <stdio.h>
#include <string.h>


// the words of an input in English and German, in the same order: the four directions of a hat behind
// the three kinds of input, the names of the keys from KEY_NAMES on
#define HAT_NAMES 3
#define KEY_NAMES 8

// GLOBAL: RCRACERS 0x0046aa44
const char* g_englishWords[107] = {
    "button", "axis", "hat", "center", "up", "right", "down", "left", "Backspace", "Tab", "Clear", "Enter", "Shift",
    "Control", "Pause", "CapsLock", "Escape", "Space", "PgUp", "PgDn", "End", "Home", "Left", "Up", "Right", "Down",
    "Insert", "Delete", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "A", "B", "C", "D", "E", "F", "G", "H", "I",
    "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "Numpad*", "Numpad+",
    "Separator", "Numpad-", "Numpad/", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
    "F13", "F14", "F15", "F16", "F17", "F18", "F19", "F20", "F21", "F22", "F23", "F24", "NumLock", "Scroll", ";", "=",
    ",", "-", ".", "/", "`", "[", "\\", "]", "'", ""
};

// "1": the names are translated
// GLOBAL: RCRACERS 0x0046abf0
const char* g_translateNames = "1";

// GLOBAL: RCRACERS 0x0046ac0c
const char* g_germanWords[107] = {
    "button", "axis", "hat", "center", "up", "right", "down", "left", "R\374ckw\344rts-l\366schen", "Tabulatortaste",
    "Clear", "Eingabetaste", "Shift", "Strg", "Pause", "Feststelltaste", "Escape-Taste", "Leertaste",
    "Bild-aufw\344rts", "Bild-abw\344rts", "Ende", "Pos1-Taste", "Links", "Aufw\344rts", "Rechts", "Abw\344rts",
    "Einfg", "Entf", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "A", "B", "C", "D", "E", "F", "G", "H", "I",
    "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "Ziffernblock *",
    "Ziffernblock +", "Separator", "Ziffernblock -", "Ziffernblock /", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8",
    "F9", "F10", "F11", "F12", "F13", "F14", "F15", "F16", "F17", "F18", "F19", "F20", "F21", "F22", "F23", "F24",
    "NumLock", "Rollen", ";", "=", ",", "-", ".", "/", "`", "[", "\\", "]", "'", ""
};

// "button 3", "axis 1", "hat up" and the names of keys, which may have a second word in front
// the "" at the end of the tables catches an unbound control; an unknown word would run past them
// FUNCTION: RCRACERS 0x0042b1c0
void __fastcall TranslateText(char* p_text)
{
    if (*g_translateNames == '1') {
        char result[0x100];
        result[0] = 0;

        for (int kind = 0; kind < 3; kind++) {
            switch (kind) {
            case 2: {
                char* found = strstr(p_text, "hat");

                if (found) {
                    found += 4;
                    const char** english = &g_englishWords[HAT_NAMES];
                    const char** german = &g_germanWords[HAT_NAMES];
                    for (int i = 0; i < 5; i++, english++, german++) {
                        if (!_stricmp(found, *english)) {
                            sprintf(p_text, "%s-%s", g_germanWords[i], *german);
                            return;
                        }
                    }
                }

                break;
            }
            case 1: {
                char* found = strstr(p_text, "axis");

                if (found) {
                    sprintf(found, "%s%c", g_germanWords[1], p_text[strlen(p_text)]);
                    return;
                }

                break;
            }
            case 0: {
                char* found = strstr(p_text, "button");

                if (found) {
                    strcpy(result, found + 6);
                    sprintf(p_text, "%s%s", g_germanWords[0], result);
                    return;
                }

                break;
            }
            }
        }

        char* words[2];
        words[0] = p_text;
        words[1] = strchr(p_text, ' ');
        int count = 1;

        if (words[1]) {
            count = 2;
            *words[1]++ = 0;
        }

        for (int word = 0; word < count; word++) {
            const char** english = &g_englishWords[KEY_NAMES];
            const char** german = &g_germanWords[KEY_NAMES];

            for (; *english; english++, german++) {
                if (!_stricmp(words[word], *english)) {
                    if (strlen(result)) {
                        strcat(result, " ");
                    }

                    strcat(result, *german);
                    goto nextWord;
                }
            }

            if (strlen(result)) {
                strcat(result, " ");
            }

            strcat(result, words[word]);
        nextWord:;
        }

        strcpy(p_text, result);
    }
}
