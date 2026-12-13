// Placeholders for functions the shell calls and that are not rebuilt yet, like src/stubs.cpp.
// proginterface.h comes first: it replaces the short TBInterface of menus/widgets.h.
#include "shell/proginterface.h"
#include "shell/gamescreen.h"

#include "shell/app.h"
#include "shell/listbox.h"
#include "shell/myeditbutton.h"
#include "shell/scrollbar.h"
#include "shell/updates.h"

// with the arguments the original passes, the function is empty
void __cdecl Trace(const char* p_format, ...)
{
}

// GLOBAL: RCRACERS 0x010dbf7c
int g_keyModifiers;
