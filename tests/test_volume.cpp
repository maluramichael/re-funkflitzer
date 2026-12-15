// Volumes (RCRacers.tbv).
#include <cctype>
#include <cstring>

#include "data/volume.h"
#include "data/wave.h"
#include "re/test.h"

using re::test::check;

namespace {

void put16(std::vector<std::uint8_t>& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>(v));
    b.push_back(static_cast<std::uint8_t>(v >> 8));
}

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    put16(b, v & 0xffff);
    put16(b, v >> 16);
}

// A volume with one entry "Hello.TXT" of three bytes. The key is 1, 2, 3, ..., the hash takes the characters 0, 1, 0
// and 5 of the upper case name.
std::vector<std::uint8_t> small_volume(std::uint32_t hash) {
    std::vector<std::uint8_t> b = {'T', 'B', 'V', 'o', 'l', 'u', 'm', 'e', 0};
    put16(b, 2000);
    put16(b, 1);
    b.insert(b.end(), {0, 1, 0, 5});
    for (std::uint8_t i = 1; i <= 0x18; ++i) b.push_back(i);
    put32(b, hash);
    put32(b, 41 + 8);
    char name[0x18] = "Hello.TXT";
    b.insert(b.end(), name, name + 0x18);
    put32(b, 3);
    b.insert(b.end(), {'a', 'b', 'c'});
    return b;
}

}  // namespace

RE_TEST(volume_finds_entries) {
    funk::Volume probe;
    check(probe.parse(small_volume(0)), "parse: " + probe.error());
    // by hand: sum = 1*'H' + 2*'E' + 3*'L' + 4*'L' + 5*'O' + 6*'.' + 7*'T' + 8*'X' + 9*'T' (16 bit), parity = xor of
    // them, the hash is (short)(parity * sum) + 'H' << 24 + 'E' << 16 + 'H' << 8 + '.'
    unsigned sum = 0;
    unsigned parity = 0;
    int key = 1;
    for (char c : std::string("HELLO.TXT")) {
        sum = (sum + static_cast<unsigned>(key++ * c)) & 0xffff;
        parity ^= static_cast<unsigned char>(c);
    }
    const auto product = static_cast<std::int16_t>(parity * sum);
    const std::uint32_t expected =
        static_cast<std::uint32_t>(static_cast<std::int32_t>(product)) + ('H' << 24) + ('E' << 16) + ('H' << 8) + '.';
    check(static_cast<std::uint32_t>(probe.hash("hello.txt")) == expected, "hash is case blind and as computed");
    check(probe.hash("c:\\some\\dir\\Hello.TXT") == probe.hash("Hello.TXT"), "only the name behind the last separator");
    funk::Volume volume;
    check(volume.parse(small_volume(expected)), "parse: " + volume.error());
    check(volume.count() == 1 && volume.name(0) == "Hello.TXT", "one entry");
    const funk::Blob entry = volume.find("data\\HELLO.txt");
    check(entry.size == 3 && std::memcmp(entry.data, "abc", 3) == 0, "found by name");
    check(!volume.find("other.txt"), "other names are not found");
}

RE_TEST(volume_rejects_bad_files) {
    auto bytes = small_volume(0);
    funk::Volume volume;
    bytes[9] = 0xd0;
    bytes[10] = 0x07;
    check(volume.parse(bytes), "version 2000 is fine");
    bytes[9] = 0xc8;
    check(!volume.parse(bytes), "other versions are not supported");
    bytes = small_volume(0);
    check(!volume.parse({bytes.begin(), bytes.end() - 1}), "data cut short");
    bytes[0] = 'X';
    check(!volume.parse(bytes), "wrong magic");
    bytes = small_volume(0);
    bytes[13] = 0x18;  // hash order beyond the name
    check(!volume.parse(bytes), "hash order outside the name");
}

RE_TEST_DATA(game_volume) {
    funk::Volume volume;
    check(volume.load(game_dir + "/RCRacers.tbv"), "RCRacers.tbv: " + volume.error());
    check(volume.version() == 2000 && volume.count() == 249, "version 2000, 249 entries");
    std::size_t sounds = 0;
    for (std::size_t i = 0; i < volume.count(); ++i) {
        check(volume.hash(volume.name(i)) == volume.stored_hash(i), "stored hash of " + volume.name(i));
        const funk::Blob found = volume.find(volume.name(i));
        check(found && found.size > 0, volume.name(i) + " is found by its name");
        std::string lower = volume.name(i);
        for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (lower.size() > 4 && lower.substr(lower.size() - 4) == ".wav") {
            funk::Wave wave;
            std::string error;
            check(funk::read_wave(volume.data(i), wave, error), volume.name(i) + ": " + error);
            ++sounds;
        }
    }
    check(sounds == 31, "31 sounds, got " + std::to_string(sounds));
}
