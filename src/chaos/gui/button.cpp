#include "chaos/gui/button.h"

// FUNCTION: RCRACERS 0x0044af30
TBIPushButton::TBIPushButton(TBIPage* p_page, int p_type, TBFile* p_file) : TBIButton(p_page, p_type, p_file)
{
    if (p_type == 2 || p_type == 6) {
        m_flags |= 1;
    }
}
