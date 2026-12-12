// four characters and a number, used as a lookup key
class Tag {
public:
    int Equals(const Tag& p_other) const;

    char m_name[4]; // 0x00
    float m_value;  // 0x04
};

// FUNCTION: RCRACERS 0x0044cbc0
int Tag::Equals(const Tag& p_other) const
{
    return p_other.m_name[0] == m_name[0] && p_other.m_name[1] == m_name[1] && p_other.m_name[2] == m_name[2] &&
           p_other.m_name[3] == m_name[3] && p_other.m_value == m_value;
}
