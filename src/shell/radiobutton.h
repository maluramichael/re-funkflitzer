#ifndef SHELL_RADIOBUTTON_H
#define SHELL_RADIOBUTTON_H

#define TBITOGGLE_CONSTRUCTOR

#include "chaos/gui/button.h"

// name from the RTTI of the original; stays on once it was pressed, SIZE 0x70
// VTABLE: RCRACERS 0x00462c38
class RadioButton : public TBIToggleButton {
public:
    RadioButton(TBIPage* p_page, int p_type, TBFile* p_file); // 0x409e20

    virtual unsigned int OnInput(unsigned int p_input);
};

#endif
