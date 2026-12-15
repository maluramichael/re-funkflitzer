#ifndef MESSAGES_H
#define MESSAGES_H

#include "chaos/misc/simbase.h"

class Font;

// the text line shown over the race view, name from the RTTI of the original
// VTABLE: RCRACERS 0x00462dc8
class Messages : public SimObject {
public:
    virtual bool OnMessage(const Message& p_message); // 0x414df0

    void Hide();
    // p_x, p_y: 0 centres, negative values count from the right or bottom edge
    void Print(const char* p_text, int p_x, int p_y, int p_color, Font* p_font);
    void Show(const char* p_text, int p_duration);
    bool OnStep(const Message& p_message);
    bool OnDraw(const Message* p_message); // 0x414e30, Race::Draw passes 0
};

extern Messages g_messages; // 0x10d2978

#endif
