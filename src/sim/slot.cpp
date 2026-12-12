// SIZE 0x28
struct SlotData {
    int m_values[10];
};

class Slot {
public:
    SlotData* GetData();

    int m_index; // 0x00
};

// GLOBAL: RCRACERS 0x010d2b28
SlotData g_slotData[16];

// FUNCTION: RCRACERS 0x004230b0
SlotData* Slot::GetData()
{
    return &g_slotData[m_index];
}
