#include "flow/cheats.h"

#include <algorithm>
#include <string_view>

#include "re/vk.h"

namespace funk {

namespace {

constexpr int kSoundOn = 0xbc6;
constexpr int kSoundOff = 0xbc7;
constexpr int kVkCapsLock = 0x14;  // behind Shift, Ctrl, Alt and Pause

struct Word {
    std::string_view text;
    bool Cheats::* on;
};

// g_cheatCodes (0x0046a588)
constexpr std::array<Word, 11> kWords{{{"MONEY", &Cheats::money},
                                       {"WIN", &Cheats::win},
                                       {"BOUNCY", &Cheats::bouncy},
                                       {"STICKY", &Cheats::sticky},
                                       {"SLIPPERY", &Cheats::slippery},
                                       {"TURBO", &Cheats::turbo},
                                       {"WAR", &Cheats::war},
                                       {"GHOST", &Cheats::ghost},
                                       {"HITME", &Cheats::hitme},
                                       {"MOON", &Cheats::moon},
                                       {"HEAVY", &Cheats::heavy}}};

char upper(int ch) {
    if (ch >= 'a' && ch <= 'z') return static_cast<char>(ch - 'a' + 'A');
    return ch > 0 && ch < 0x80 ? static_cast<char>(ch) : '\0';
}

// The keys for which Windows sends no character, or a control character: with them the original has a key but no
// character (HandleKeyMessage 0x004393e0, then Idle 0x004017e0), which matches no letter.
bool types_nothing(int vk) {
    return vk == re::kVkBack || vk == re::kVkTab || vk == re::kVkReturn || vk == re::kVkEscape ||
           (vk >= re::kVkShift && vk <= kVkCapsLock) || (vk >= re::kVkPrior && vk <= re::kVkDown) ||
           vk == re::kVkInsert || vk == re::kVkDelete || (vk >= re::kVkF1 && vk <= re::kVkF12);
}

}  // namespace

Cheats::Toggle Cheats::key(int vk, int ch) {
    Toggle toggle;
    if (ch == 0 && !types_nothing(vk)) return toggle;  // the character follows as an entry of its own
    const char typed = upper(ch);
    for (std::size_t i = 0; i < kWords.size(); ++i) {
        const Word& word = kWords[i];
        typed_[i] = typed == word.text[typed_[i]] ? typed_[i] + 1 : 0;
        if (typed_[i] < word.text.size()) continue;
        typed_[i] = 0;
        bool& on = this->*word.on;
        on = !on;
        toggle.sound = on ? kSoundOn : kSoundOff;
        toggle.message = std::string(word.text) + (on ? " aktiviert" : " deaktiviert");
    }
    return toggle;
}

float Cheats::scaled(float gravity) const {
    if (moon) gravity *= 0.5f;
    if (heavy) gravity += gravity;
    return gravity;
}

bool may_cheat(const std::string& player_name) {
    constexpr std::string_view kName = "I CHEAT";
    return std::equal(player_name.begin(), player_name.end(), kName.begin(), kName.end(),
                      [](char a, char b) { return upper(static_cast<unsigned char>(a)) == b; });
}

}  // namespace funk
