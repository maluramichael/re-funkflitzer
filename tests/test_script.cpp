// Track scripts (.cs).
#include <cstring>
#include <fstream>
#include <iterator>

#include "re/ci_path.h"
#include "data/script.h"
#include "re/test.h"

using re::test::check;

namespace {

void put32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

// The smallest valid script: 21 tables of 4 bytes each, the counts in five of them, the strings at the end.
std::vector<std::uint8_t> small_script() {
    std::vector<std::uint8_t> b;
    put32(b, 0xacacacac);
    put32(b, 0x27);
    put32(b, 3);  // start task
    put32(b, 0);  // title at 0 in the strings
    put32(b, 6);  // description at 6
    put32(b, 2);
    for (std::uint32_t i = 0; i < 21; ++i) put32(b, 0x54 + i * 4);  // header
    for (std::uint32_t i = 0; i < 21; ++i)
        put32(b, i == 9 ? 4 : i == 10 ? 5 : i == 11 ? 6 : i == 13 ? 7 : i == 14 ? 8 : 0);
    const char text[] = "Title\0Words";
    b.insert(b.end(), text, text + sizeof(text));
    return b;
}

}  // namespace

RE_TEST(script_small) {
    auto bytes = small_script();
    // the strings are the 20th table: point it at the text and make the last table cover it too
    const std::uint32_t strings = 0x54 + 21 * 4;
    std::memcpy(&bytes[0x18 + 19 * 4], &strings, 4);
    std::memcpy(&bytes[0x18 + 20 * 4], &strings, 4);
    funk::ScriptData script;
    std::string error;
    check(funk::read_script({bytes.data(), bytes.size()}, script, error), "read: " + error);
    check(script.start_task == 3 && script.unknown14 == 2, "file head");
    check(script.title == "Title" && script.description == "Words", "strings");
    check(script.part_count == 4 && script.prop_count == 5 && script.task_count == 6 && script.sprite_count == 7 &&
              script.sound_count == 8,
          "counts");
}

RE_TEST(script_rejects_bad_files) {
    auto bytes = small_script();
    funk::ScriptData script;
    std::string error;
    check(!funk::read_script({bytes.data(), 0x30}, script, error), "head cut short");
    auto wrong = bytes;
    wrong[0] = 0;
    check(!funk::read_script({wrong.data(), wrong.size()}, script, error), "wrong magic");
    auto far = bytes;
    far[0x18 + 5 * 4 + 2] = 0x7f;  // table 5 far behind the end
    check(!funk::read_script({far.data(), far.size()}, script, error), "table beyond the end");
    auto backwards = bytes;
    backwards[0x18 + 4 * 4] = 0xff;  // table 4 behind table 5
    check(!funk::read_script({backwards.data(), backwards.size()}, script, error), "tables out of order");
}

RE_TEST_DATA(frogpond_script) {
    std::ifstream in(re::ci_path(game_dir + "/Data/frogpond.cs"), std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    funk::ScriptData script;
    std::string error;
    check(funk::read_script({bytes.data(), bytes.size()}, script, error), "frogpond.cs: " + error);
    check(script.title == "Froschteich", "title " + script.title);
    check(script.part_count == 4 && script.prop_count == 2 && script.task_count == 8 && script.sprite_count == 2 &&
              script.sound_count == 13,
          "counts 4 parts, 2 props, 8 tasks, 2 sprites, 13 sounds");
    check(script.table_begin(funk::kStrings) == 0x18 + 0x131c && script.table_end(funk::kMembers) == bytes.size(),
          "tables");
}
