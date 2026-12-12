#ifndef SIMBASE_H
#define SIMBASE_H

// header of everything that is sent to a SimObject
struct Message {
    unsigned int m_id;
};

// base of the objects that receive messages
class SimObject {
public:
    SimObject() { m_unk0x04 = 0; }
    virtual bool OnMessage(const Message& p_message) = 0; // vtable+0x00
    virtual bool Unk0x04(int p_unused) { return 0; }      // vtable+0x04

    int m_unk0x04; // 0x04
};

// passes a message to the registered objects until one of them takes it
class MessageRouter {
public:
    bool Dispatch(const Message& p_message);

    char m_unk0x00[8];
    SimObject* m_objects[8]; // 0x08
    int m_count;             // 0x28
};

#endif
