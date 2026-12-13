// the list of all string tables
#include "chaos/misc/stringtable.h"

// GLOBAL: RCRACERS 0x010dcc98
TBText* g_stringTables;

// FUNCTION: RCRACERS 0x0043c8e0
TBText::TBText()
{
    memset(&m_nextTable, 0, sizeof(TBText) - sizeof(TBResource));
    m_nextTable = g_stringTables;
    g_stringTables = this;
}
