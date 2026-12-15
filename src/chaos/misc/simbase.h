#ifndef SIMBASE_H
#define SIMBASE_H

// header of everything that is sent to a SimObject
struct Message {
    unsigned int m_id;
};

// base of the objects that receive messages
// VTABLE: RCRACERS 0x004631a4
class SimObject {
public:
    SimObject() : m_unk0x04(0) {}
    virtual bool OnMessage(const Message& p_message) = 0; // vtable+0x00
    virtual bool Unk0x04(int p_unused) { return 0; }      // vtable+0x04

    int m_unk0x04; // 0x04
};

// up to 8 objects, name from the RTTI of the original
// VTABLE: RCRACERS 0x004639a0
class SimGroup : public SimObject {
public:
    SimGroup();
    virtual bool OnMessage(const Message& p_message);
    virtual bool Unk0x04(int p_unused);
    virtual void Add(SimObject* p_object);    // vtable+0x08
    virtual void Remove(SimObject* p_object); // vtable+0x0c
    void Clear();

    SimObject* m_objects[8]; // 0x08
    int m_count;             // 0x28
};

#endif
