// Broken game files end in an error with a message, never in a crash, a read out of bounds or a giant allocation. The
// cases change bytes of files at random places, always the same ones (seeded). They find most with the sanitizers
// (docs/cpp-rules.md of anvil). For a longer search FUNKFLITZER_TEST_BROKEN_ROUNDS
// multiplies how often each file is changed, and FUNKFLITZER_TEST_BROKEN_SEED picks other places.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "audio/cd_import.h"
#include "audio/mixer.h"
#include "audio/music.h"
#include "data/avi.h"
#include "data/bitmap.h"
#include "data/controls.h"
#include "data/depth.h"
#include "data/font.h"
#include "data/grid.h"
#include "data/inifile.h"
#include "data/model.h"
#include "data/playerfile.h"
#include "data/resblock.h"
#include "data/script.h"
#include "data/tbanim.h"
#include "data/tbfile.h"
#include "data/tbfont.h"
#include "data/tbpage.h"
#include "data/volume.h"
#include "data/wave.h"
#include "re/ci_path.h"
#include "re/test.h"
#include "sim/race_picture.h"
#include "sim/race_sim.h"
#include "sim/script_vm.h"
#include "small_files.h"
#include "ui/page.h"
#include "ui/resources.h"
#include "ui/text.h"
#include "world/track.h"

using re::test::check;
using namespace funk::test;
namespace fs = std::filesystem;

namespace {

using Read = std::function<bool(funk::Blob, std::string&)>;

std::uint32_t next(std::uint32_t& state) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

std::uint32_t below(std::uint32_t& state, std::size_t limit) {
    return limit == 0 ? 0 : static_cast<std::uint32_t>((next(state) >> 8) % limit);
}

int rounds(int normal) {
    const char* text = std::getenv("FUNKFLITZER_TEST_BROKEN_ROUNDS");
    return text ? normal * std::max(std::atoi(text), 1) : normal;
}

std::uint32_t seed(std::uint32_t normal) {
    const char* text = std::getenv("FUNKFLITZER_TEST_BROKEN_SEED");
    const std::uint32_t other = text ? static_cast<std::uint32_t>(std::atoi(text)) * 0x9e3779b9u : 0;
    return (normal ^ other) ? normal ^ other : 1;  // xorshift stays at 0
}

// Overwrites a value of 1, 2 or 4 bytes with one that is likely to hurt: limits, small numbers, neighbours of the old.
void change_value(Bytes& bytes, std::size_t at, std::uint32_t& state) {
    static constexpr std::uint32_t kNasty[] = {0,      1,       2,          0x7f,       0xff,      0x7fff,
                                               0xffff, 0x10000, 0x7fffffff, 0x80000000, 0xffffffff};
    static constexpr std::size_t kWidths[] = {1, 2, 4};
    const std::size_t width = std::min(kWidths[below(state, std::size(kWidths))], bytes.size() - at);
    std::uint32_t value = 0;
    std::memcpy(&value, bytes.data() + at, width);
    switch (below(state, 3)) {
        case 0:
            value = kNasty[below(state, std::size(kNasty))];
            break;
        case 1:
            value = next(state);
            break;
        default:
            value += below(state, 9) - 4u;
            break;
    }
    std::memcpy(bytes.data() + at, &value, width);
}

// One to four changed values, half of them in the first bytes, where the counts and offsets are; sometimes cut short.
Bytes damaged(const Bytes& original, std::uint32_t& state) {
    Bytes bytes = original;
    for (std::uint32_t n = below(state, 4) + 1; n > 0; --n) {
        const std::size_t reach = below(state, 2) == 0 ? std::min<std::size_t>(bytes.size(), 0x100) : bytes.size();
        change_value(bytes, below(state, reach), state);
    }
    if (below(state, 8) == 0) bytes.resize(below(state, bytes.size()));
    return Bytes(bytes);  // a copy has no spare room behind the end that would hide a read beyond it
}

// Success or an error with a message is the right answer to a broken file. Running out of memory is not: then a size
// from the file was believed.
void expect_answer(const std::string& what, const Bytes& bytes, const Read& read) {
    std::string error;
    try {
        if (!read({bytes.data(), bytes.size()}, error) && error.empty()) check(false, what + ": no message");
    } catch (const std::exception& e) {
        check(false, what + ": " + e.what());
    }
}

void read_damaged(const std::string& what, const Bytes& original, int count, const Read& read) {
    if (original.empty()) return;
    std::uint32_t state = seed(0x7654321u);
    for (int round = 0; round < count; ++round)
        expect_answer(what + " round " + std::to_string(round), damaged(original, state), read);
}

// ---- the readers, each with the first use the game makes of what they return ----

bool use_frames(funk::Blob b, std::string& error) {
    const int count = std::min(funk::frame_count(b), 4);
    bool ok = true;
    if (count < 1) error = "no frames";
    for (int i = 0; i < count; ++i) {
        funk::IndexedImage image;
        ok = funk::decode_frame(b, i, image, error) && ok;
    }
    return ok && count > 0;
}

bool use_depth(funk::Blob b, std::string& error) {
    funk::DepthFrame frame;
    return funk::decode_depth_frame(b, 0, frame, error);
}

bool use_model(funk::Blob b, std::string& error) {
    funk::Model model;
    return funk::read_model(b, model, error);
}

bool use_grid(funk::Blob b, std::string& error) {
    funk::TrackGrid raw;
    if (!funk::read_grid(b, raw, error)) return false;
    const funk::sim::Grid grid(std::move(raw));
    for (const float at : {0.0f, 1.5f, -3.0f, 1e9f, -1e30f}) {  // cars leave the track
        const funk::Vec3 p{at, at * 0.5f, 0};
        funk::Vec3 normal;
        grid.get_normal(p, normal);
        grid.get_type(p);
        grid.is_inside(p);
    }
    return true;
}

bool use_font(funk::Blob b, std::string& error) {
    funk::BitmapFont font;
    if (!funk::read_font(b, font, error)) return false;
    int width = 0;
    for (int c = 0; c < 256; ++c) font.glyph(c, width);
    return true;
}

// The start code and a few frames of the script on a track without parts and vehicles
bool use_script(funk::Blob b, std::string& error) {
    funk::ScriptData script;
    if (!funk::read_script(b, script, error)) return false;
    const auto sim = std::make_unique<funk::sim::RaceSim>();
    sim->track_parts.load(script);
    sim->sound.enabled = true;
    if (!sim->script.load(*sim, script, funk::ResBlock(), error)) return false;
    for (std::uint32_t frame = 1; frame < 4; ++frame) sim->script.run_frame(frame);
    return true;
}

bool use_palette(funk::Blob b, std::string& error) {
    funk::Palette palette;
    return funk::decode_palette(b, palette, error);
}

bool use_riff_palette(funk::Blob b, std::string& error) {
    funk::Palette palette;
    return funk::read_riff_palette(b, palette, error);
}

bool use_bitmap_table(funk::Blob b, std::string& error) {
    funk::BitmapTable table;
    return funk::read_bitmap_table(b, table, error);
}

bool use_anim(funk::Blob b, std::string& error) {
    funk::ui::Anim anim;
    if (!funk::read_anim(b, anim.data, error)) return false;
    funk::BitmapTable table;
    const Bytes images = small_bitmap_table();
    if (!funk::read_bitmap_table({images.data(), images.size()}, table, error)) return false;
    anim.tables.assign(anim.data.tables.size(), &table);
    funk::ui::Canvas canvas(64, 48);
    for (const int id : {-1, 0, 1, 2}) {
        anim.data.sequence_start(id);
        anim.data.sequence_length(id);
    }
    for (int i = 0; i < std::min(anim.data.count(), 8); ++i)
        for (int flags = 0; flags < 4; ++flags) anim.draw(canvas, static_cast<unsigned>(i), 3, 4, flags);
    return true;
}

bool use_tbfont(funk::Blob b, std::string& error) {
    funk::TbFont font;
    if (!funk::read_tbfont(b, font, error)) return false;
    funk::ui::Canvas canvas(64, 48);
    funk::ui::draw_string(canvas, font, "Funk Flitzer 1", 2, 3);
    font.text_width("Funk", -1, true);
    font.text_height("Funk", -1);
    return true;
}

bool use_page(funk::Blob b, std::string& error) {
    funk::PageData page;
    return funk::read_page(b, page, error);
}

bool use_wave(funk::Blob b, std::string& error) {
    funk::Wave wave;
    funk::audio::Pcm pcm;
    return funk::read_wave(b, wave, error) && funk::audio::pcm_from_wave(wave, pcm, error);
}

bool use_film(funk::Blob b, std::string& error) {
    funk::AviFilm film;
    if (!film.open(b, error)) return false;
    funk::Image picture;
    for (int i = 0; i < 3 && film.next_frame(picture);) ++i;
    return true;
}

bool use_resblock(funk::Blob b, std::string& error) {
    funk::ResBlock block;
    const bool ok = block.parse(Bytes(b.data, b.data + b.size));
    error = block.error();
    std::size_t sum = 0;
    for (std::size_t i = 0; i < block.count(); ++i)
        if (const funk::Blob data = block.data(i); data.size) sum += data.data[data.size - 1];
    return ok || sum;
}

bool use_volume(funk::Blob b, std::string& error) {
    funk::Volume volume;
    const bool ok = volume.parse(Bytes(b.data, b.data + b.size));
    error = volume.error();
    std::size_t sum = 0;
    for (std::size_t i = 0; i < volume.count(); ++i)
        if (const funk::Blob data = volume.data(i); data.size) sum += data.data[data.size - 1];
    volume.find("A.PAL");
    return ok || sum;
}

bool use_player(funk::Blob b, std::string& error) {
    funk::PlayerFile player;
    if (!funk::read_player_file(b, player, error)) return false;
    return !funk::write_player_file(player).empty();
}

bool use_ini(funk::Blob b, std::string& error) {
    funk::IniFile ini;
    if (!ini.parse(b, error)) return false;
    funk::load_key_bindings(ini);
    for (const auto& device : funk::load_control_bindings(ini).words)
        for (const std::string& word : device) funk::parse_binding(1, word);
    ini.get_int("Prefs", "raceLength", 1);
    ini.get_double("Physics", "LogicTimeStep", 0.1f);
    return true;
}

bool use_music(funk::Blob b, const char* name, std::string& error) {
    const auto source = funk::audio::open_music(Bytes(b.data, b.data + b.size), name, error);
    if (!source) return false;
    std::vector<std::int16_t> samples(2048);
    source->read(samples.data(), samples.size() / 2);
    source->rewind();
    return true;
}

bool use_cue(funk::Blob b, std::string& error) {
    const std::string cue(b.data, b.data + b.size);
    return !funk::audio::cue_audio_tracks(cue, [](const std::string&) { return 1u << 20; }, error).empty();
}

struct Format {
    const char* extension;
    Bytes small;
    Read read;
};

Bytes text_bytes(const std::string& s) {
    return Bytes(s.begin(), s.end());
}

const std::vector<Format>& formats() {
    static const std::vector<Format> all = {
        {".bmx", small_frames(0, Bytes(8, 7)), use_frames},
        {".bmx", small_frames(6, packed_frame_data(Bytes(8, 7))), use_frames},
        {".bmx", small_frames(0xd, {0x84, 7, 0, 2, 5, 6, 0}), use_frames},
        {".bmx", small_frames(0x6d, packed_frame_data({0x84, 7, 0, 2, 5, 6, 0})), use_frames},
        {".zbx", small_frames(0, Bytes(8, 7)), use_depth},
        {".zbx", small_frames(6, packed_frame_data(Bytes(8, 7))), use_depth},
        {".mod", small_model(), use_model},
        {".grd", small_grid(), use_grid},
        {".fnx", small_font(), use_font},
        {".cs", small_script({0x50}, {0, 0}), use_script},
        {".plx", Bytes(1024), use_palette},
        {".pal", small_palette(), use_riff_palette},
        {".tbb", small_bitmap_table(), use_bitmap_table},
        {".tba", small_anim(), use_anim},
        {".anm", small_anim(), use_anim},
        {".tbf", small_tbfont(), use_tbfont},
        {".tbi", small_page(), use_page},
        {".wav", small_wave("RIFF"), use_wave},
        {".wav", small_wave("TBW1"), use_wave},
        {".avi", small_film(), use_film},
        {".rbx", small_resblock({{"A.PLX", Bytes(16, 1)}, {"B.BMX", {}}}), use_resblock},
        {".tbv", small_volume(), use_volume},
        {".dat", funk::write_player_file(funk::new_player("Test")), use_player},
        {".ini", text_bytes("[Prefs]\nraceLength=3\n[Keyboard]\nactive=true\nFire=Space\nTrick2=Control 1\n"), use_ini},
        {".cue",
         text_bytes("FILE \"a b.bin\" BINARY\nTRACK 01 MODE1/2352\nINDEX 01 00:00:00\nTRACK 02 AUDIO\nINDEX 00 "
                    "00:01:00\nINDEX 01 00:02:00\n"),
         use_cue},
    };
    return all;
}

std::string extension_of(const std::string& name) {
    std::string extension = fs::path(name).extension().string();
    for (char& c : extension) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return extension;
}

Bytes read_file(const std::string& path) {
    std::ifstream in(re::ci_path(path), std::ios::binary);
    return Bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

void write_file(const fs::path& path, const Bytes& bytes) {
    std::ofstream(path, std::ios::binary)
        .write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

// `per_format` entries of every format in an archive, spread over it, each damaged `count` times.
template <class Archive>
void read_damaged_entries(const std::string& path, const Archive& archive, std::size_t per_format, int count) {
    std::map<std::string, std::vector<std::size_t>> entries;
    for (std::size_t i = 0; i < archive.count(); ++i) entries[extension_of(archive.name(i))].push_back(i);
    for (const auto& [extension, indexes] : entries) {
        const auto format = std::find_if(formats().begin(), formats().end(),
                                         [&, &wanted = extension](const Format& f) { return f.extension == wanted; });
        if (format == formats().end()) continue;
        const std::size_t step = std::max<std::size_t>(indexes.size() / per_format, 1);
        for (std::size_t i = 0; i < indexes.size(); i += step) {
            const funk::Blob data = archive.data(indexes[i]);
            read_damaged(path + "/" + archive.name(indexes[i]), Bytes(data.data, data.data + data.size), count,
                         format->read);
        }
    }
}

// A game folder in the temporary directory, removed at the end.
class GameCopy {
public:
    explicit GameCopy(const std::string& name) : root_(fs::temp_directory_path() / name) {
        fs::remove_all(root_);
        fs::create_directories(root_ / "Data");
    }
    ~GameCopy() {
        std::error_code ignored;
        fs::remove_all(root_, ignored);
    }
    GameCopy(const GameCopy&) = delete;
    GameCopy& operator=(const GameCopy&) = delete;
    std::string path() const { return root_.string(); }
    void put(const std::string& name, const Bytes& bytes) const { write_file(root_ / name, bytes); }

private:
    fs::path root_;
};

// The entries of an archive a race reads, without the sounds, which are most of it.
std::vector<std::pair<std::string, Bytes>> race_entries(const std::string& path) {
    funk::ResBlock block;
    check(block.load(path), "read " + path);
    std::vector<std::pair<std::string, Bytes>> out;
    for (std::size_t i = 0; i < block.count(); ++i) {
        const funk::Blob data = block.data(i);
        if (extension_of(block.name(i)) != ".wav")
            out.emplace_back(block.name(i), Bytes(data.data, data.data + data.size));
    }
    return out;
}

// Loads the race of the folder and runs it a little. A damaged track may still be a track.
void race(const std::string& what, const std::string& game_dir, bool picture) {
    try {
        const auto sim = std::make_unique<funk::sim::RaceSim>();
        sim->sound.enabled = true;
        funk::sim::SimOptions options;
        options.game_dir = game_dir;
        std::string error;
        if (!sim->load(options, error)) {
            if (error.empty()) check(false, what + ": no message");
            return;
        }
        for (int i = 0; i < 400; ++i) sim->step();
        if (!picture) return;
        funk::Track track;
        if (!funk::load_track(game_dir + "/Data", sim->track_name, track, error)) return;
        funk::sim::RacePicture(*sim, track, game_dir + "/Data").render();
    } catch (const std::exception& e) {
        check(false, what + ": " + e.what());
    }
}

}  // namespace

RE_TEST(broken_small_files_are_whole_at_first) {
    for (const Format& f : formats()) {
        std::string error;
        check(f.read({f.small.data(), f.small.size()}, error), std::string(f.extension) + " " + error);
    }
}

RE_TEST(broken_small_files) {
    for (const Format& f : formats()) read_damaged(f.extension, f.small, rounds(2000), f.read);
    read_damaged("music", small_wave("RIFF"), rounds(1000),
                 [](funk::Blob b, std::string& error) { return use_music(b, "track02.wav", error); });
}

// Each of these crashed, hung or reserved gigabytes before (or could on 32 bits).
RE_TEST(broken_sizes_are_refused) {
    std::string error;
    Bytes frame = small_frames(6, packed_frame_data(Bytes(8, 7)));
    std::memset(&frame[0x14], 0xff, 4);  // 65535 x 65535 pixels
    std::memset(&frame[0x20], 0xff, 4);  // and as many unpacked bytes
    check(!use_frames({frame.data(), frame.size()}, error) && !error.empty(), "a frame of 4 GB: " + error);
    error.clear();
    check(!use_depth({frame.data(), frame.size()}, error) && !error.empty(), "a depth frame of 4 GB: " + error);

    constexpr std::uint32_t kParts = 20000;
    const Bytes one = small_model();
    Writer model;  // 20000 parts that all use the same 20000 key frames
    model.add(Bytes(one.begin(), one.begin() + 0x24)).u32({kParts - 1});
    const std::uint32_t part = 0x28 + kParts * 4;
    for (std::uint32_t i = 0; i < kParts; ++i) model.u32({part});
    model.zeros(0x18).u32({0, kParts}).zeros(0x50 - 0x20 + 4).zeros(std::size_t{kParts} * 0x3c);
    error.clear();
    check(!use_model({model.bytes.data(), model.bytes.size()}, error) && !error.empty(), "a shared table: " + error);
}

RE_TEST(broken_film_header) {
    const auto open = [](const Bytes& tag, std::size_t offset, std::uint32_t value) {
        Bytes film = small_film();
        const auto at = std::search(film.begin(), film.end(), tag.begin(), tag.end());
        std::memcpy(&film[static_cast<std::size_t>(at - film.begin()) + offset], &value, sizeof value);
        std::string error;
        return use_film({film.data(), film.size()}, error) ? std::string("opened") : error;
    };
    check(open({'s', 't', 'r', 'f'}, 8 + 8, 0x80000000u) == "bad video size", "a height that has no positive value");
    // the format of the sound: tag 1 and 2 channels, then the rate
    check(open({1, 0, 2, 0}, 4, 0xffffffffu) == "sample rate of the sound", "a rate that would be negative");
}

RE_TEST(broken_volume_leaves_no_hash) {
    Bytes bytes = small_volume();
    bytes[13] = 0xff;  // the first byte of the hash order, outside of a name
    funk::Volume volume;
    check(!volume.parse(bytes) && !volume.find("A.PAL"), "a refused volume can still be asked");
}

RE_TEST(broken_script_that_never_ends) {
    const auto fault = [](const std::vector<int>& expressions, std::int32_t first_member = 0) {
        const Bytes bytes = small_script({0x71, 2, 0x50}, expressions);
        funk::ScriptData script;
        std::string error;
        const auto sim = std::make_unique<funk::sim::RaceSim>();
        check(funk::read_script({bytes.data(), bytes.size()}, script, error), "read: " + error);
        std::memcpy(&script.bytes[script.table_begin(funk::kCollections)], &first_member, sizeof first_member);
        sim->track_parts.load(script);
        sim->script.load(*sim, script, funk::ResBlock(), error);
        return sim->script.fault();
    };
    // expression 2: sprite 1 goes to the point that expression 2 gives
    check(fault({0, 0, 3, 4, 0x8002, 1, 0xa042}) == "expressions need each other without end", "a point of itself");
    // members far below zero, whose position in the file wraps around to just before its start
    for (std::int32_t first = -400; first < 0; ++first) {
        const std::string why = fault({0, 0, 4, 8, 0, 0x6031, 0, 0x5003}, first);
        if (!why.empty() && why != "table beyond the end of the file") check(false, why);
    }
}

RE_TEST(broken_script_numbers_at_the_limit) {
    const Bytes bytes = small_script({0x50}, {0, 0});
    funk::ScriptData script;
    std::string error;
    const auto sim = std::make_unique<funk::sim::RaceSim>();
    check(funk::read_script({bytes.data(), bytes.size()}, script, error), "read: " + error);
    constexpr std::int32_t kMax = std::numeric_limits<std::int32_t>::max();
    std::memcpy(&script.bytes[script.table_begin(funk::kProps) + 0x60 + 4], &kMax, sizeof kMax);  // number of a prop
    check(sim->script.load(*sim, script, funk::ResBlock(), error), "a prop with the highest number: " + error);

    sim->sound.enabled = true;
    check(sim->sound.scale(0, 0, 0, kMax) == kMax, "the highest volume");
}

RE_TEST(broken_directions_without_length) {
    const auto finite = [](const funk::sim::Vehicle& vehicle) {
        for (std::size_t i = 0; i < 9; ++i)
            if (!std::isfinite(vehicle.matrix[i])) return false;
        return true;
    };
    for (const funk::Vec3& way : {funk::Vec3{0, 0, 0}, funk::Vec3{0, 0, 5}, funk::Vec3{1e-30f, 0, 1}}) {
        funk::sim::Vehicle vehicle;
        vehicle.unk0x004231a0(way);
        check(finite(vehicle), "a way that leads nowhere on the ground");
    }
    funk::sim::Vehicle vehicle;
    vehicle.matrix = {};
    vehicle.tilt({0, 0}, 1.0f);
    check(finite(vehicle), "axes without length");
}

RE_TEST(broken_settings_leave_no_zero_to_divide_by) {
    const std::string text =
        "[Physics]\nLogicTimeStep=0\n"
        "[buggy]\nSpeed=0\nAccel=0\nTurning=0\nMotorUpgrade0TopSpeedMult=0\nMotorUpgrade1AccelMult=1e30\n"
        "MotorUpgrade2TopSpeedMult=0.5\n";
    funk::IniFile ini;
    std::string error;
    check(ini.parse({reinterpret_cast<const std::uint8_t*>(text.data()), text.size()}, error), "settings: " + error);
    const funk::sim::CarType car = funk::sim::init_car_types(ini, 1.0f, 0)[0];
    check(car.speed == 0.876f && car.accel == 3.96f && car.turning == 0.0021f, "a rating of 0 drives like 1");
    check(car.motor_top_speed[0] == 0.8f && car.motor_accel[1] == 0.85f, "useless factors give the usual ones");
    check(car.motor_top_speed[2] == 0.5f, "a factor that works stays as it is");
}

// Zeros, ones and noise behind the first bytes of each format, so that the magic number is right.
RE_TEST(broken_files_of_every_kind) {
    std::uint32_t state = seed(0x2468ace1u);
    for (const Format& f : formats()) {
        for (const std::size_t head : {0u, 4u, 12u, 24u}) {
            for (const std::size_t size : {0u, 1u, 4u, 16u, 0x7cu, 0x100u, 0x1000u}) {
                for (int kind = 0; kind < 3; ++kind) {
                    Bytes bytes(f.small.begin(),
                                f.small.begin() + static_cast<std::ptrdiff_t>(std::min(head, f.small.size())));
                    for (std::size_t i = 0; i < size; ++i)
                        bytes.push_back(static_cast<std::uint8_t>(kind == 0   ? 0
                                                                  : kind == 1 ? 0xff
                                                                              : below(state, 256)));
                    expect_answer(std::string(f.extension) + " of " + std::to_string(size) + " bytes", Bytes(bytes),
                                  f.read);
                }
            }
        }
    }
}

// Code and expressions of a script made of real instructions with arguments that need not fit.
RE_TEST(broken_script_code) {
    static constexpr int kInstructions[] = {0x13, 0x32, 0x22, 0x40, 0x50, 0x61, 0x71};
    static constexpr int kFunctions[] = {
        0x1031, 0x1021, 0x1011, 0x2012, 0x2042, 0x2052, 0x2092, 0x20a2, 0x3012, 0x5003, 0x6031, 0x6023, 0x6012, 0x6041,
        0x7022, 0x7011, 0x7041, 0x9031, 0x9012, 0x9041, 0xa031, 0xa023, 0xa012, 0xa042, 0xb031, 0xb023, 0xb052, 0xb041,
        0xc022, 0xc011, 0xd022, 0xe023, 0xe012, 0xe031, 0xf031, 0xf022, 0xf011, 0xf050, 0xf052, 0xf055, 0xf054};
    std::uint32_t state = seed(0x13579bdfu);
    const auto small_number = [&] {
        static constexpr int kIds[] = {0,   1,   2,   3,   100, 200, 209,    210,   500,
                                       600, 700, 703, 800, 900, 902, 0x7fff, 0x8000};
        return below(state, 3) == 0 ? kIds[below(state, std::size(kIds))] : static_cast<int>(below(state, 24));
    };
    for (int round = 0; round < rounds(4000); ++round) {
        std::vector<int> code, expressions = {0, 0};
        for (int i = 0; i < 12; ++i) {
            code.push_back(kInstructions[below(state, std::size(kInstructions))]);
            for (int n = code.back() & 0xf; n > 0; --n) code.push_back(small_number());
        }
        code.push_back(0x50);
        for (int i = 0; i < 6; ++i) {  // values, then a function that takes them
            const int function = kFunctions[below(state, std::size(kFunctions))];
            const int values = function & 0xf;
            expressions.push_back(values + 1);
            expressions.push_back(1 << values);
            for (int n = 0; n < values; ++n)
                expressions.push_back(below(state, 8) == 0 ? 0x8000 + small_number() : small_number());
            expressions.push_back(function);
        }
        expect_answer("script code round " + std::to_string(round), small_script(code, expressions), use_script);
    }
}

RE_TEST_DATA(broken_volume_files) {
    funk::Volume volume;
    check(volume.load(game_dir + "/RCRacers.tbv"), "read RCRacers.tbv");
    read_damaged_entries("RCRacers.tbv", volume, 6, rounds(20));
}

RE_TEST_DATA(broken_archive_files) {
    for (const char* name : {"main", "frogpond"}) {
        funk::ResBlock block;
        check(block.load(game_dir + "/Data/" + name + ".rbx"), std::string("read ") + name);
        read_damaged_entries(name, block, 6, rounds(20));
    }
}

RE_TEST_DATA(broken_script_and_player_files) {
    for (const char* name :
         {"backyard", "extreme", "frogpond", "haunted", "hillbilly", "minigolf", "ultimate", "undercon"})
        read_damaged(name, read_file(game_dir + "/Data/" + name + ".cs"), rounds(100), use_script);
    read_damaged("RCRacers.ini", read_file(game_dir + "/RCRacers.ini"), rounds(20), use_ini);
    read_damaged("control1.ini", read_file(game_dir + "/control1.ini"), rounds(100), use_ini);
}

// The whole way of a damaged track: its script, model, grid and pictures in a race.
RE_TEST_DATA(broken_track_in_a_race) {
    const GameCopy copy("funkflitzer_broken_race");
    const Bytes ini = read_file(game_dir + "/RCRacers.ini");
    const Bytes script = read_file(game_dir + "/Data/frogpond.cs");
    const auto track = race_entries(game_dir + "/Data/frogpond.rbx");
    copy.put("Data/main.rbx", small_resblock(race_entries(game_dir + "/Data/main.rbx")));
    copy.put("Data/frogpond.rbx", small_resblock(track));
    copy.put("Data/frogpond.cs", script);
    copy.put("RCRacers.ini", ini);
    race("the undamaged race", copy.path(), true);

    std::uint32_t state = seed(0x1234567u);
    for (int round = 0; round < rounds(12); ++round) {
        copy.put("Data/frogpond.cs", damaged(script, state));
        race("script round " + std::to_string(round), copy.path(), round % 4 == 0);
    }
    copy.put("Data/frogpond.cs", script);
    for (int round = 0; round < rounds(12); ++round) {
        auto entries = track;
        for (auto& [name, data] : entries)
            if (!data.empty() && (name.compare(0, 6, "TRACK.") == 0 || below(state, 4) == 0))
                data = damaged(data, state);
        copy.put("Data/frogpond.rbx", small_resblock(entries));
        race("track round " + std::to_string(round), copy.path(), true);
    }
    copy.put("Data/frogpond.rbx", small_resblock(track));
    for (int round = 0; round < rounds(6); ++round) {
        // numbers of the settings, not the bytes of their names
        std::string text(ini.begin(), ini.end());
        for (std::size_t at = 0; (at = text.find('=', at)) != std::string::npos; ++at) {
            static const char* const kValues[] = {"=99999999", "=-1", "=0", "=1e30", "=-99999999999", "="};
            if (below(state, 10) == 0) text.insert(at, kValues[below(state, std::size(kValues))]);
        }
        copy.put("RCRacers.ini", text_bytes(text));
        race("settings round " + std::to_string(round), copy.path(), false);
    }
}

// The menus from a damaged volume: every page that still loads is drawn.
RE_TEST_DATA(broken_menu_pages) {
    funk::Volume volume;
    const Bytes original = read_file(game_dir + "/RCRacers.tbv");
    check(volume.parse(original), "read RCRacers.tbv");
    std::vector<std::string> pages;
    std::vector<std::pair<std::size_t, std::size_t>> places;  // offset and size of what the pages read
    for (std::size_t i = 0; i < volume.count(); ++i) {
        const std::string extension = extension_of(volume.name(i));
        if (extension == ".tbi") pages.push_back(volume.name(i));
        if (extension == ".tbi" || extension == ".tba" || extension == ".tbb") {
            // the data lies behind its name (0x18 bytes) and size: find it by the offset the entry table gives
            std::uint32_t record = 0;
            std::memcpy(&record, &original[9 + 4 + 4 + 0x18 + i * 8 + 4], sizeof record);
            places.emplace_back(record + 0x1c, volume.data(i).size);
        }
    }
    const GameCopy copy("funkflitzer_broken_menu");
    copy.put("Data/main.rbx", small_resblock({}));
    std::uint32_t state = seed(0xabcdef1u);
    for (int round = 0; round < rounds(4); ++round) {
        Bytes bytes = original;
        for (const auto& [offset, size] : places)
            if (size) change_value(bytes, offset + below(state, std::min<std::size_t>(size, 0x80)), state);
        copy.put("RCRacers.tbv", bytes);
        funk::ui::Resources resources;
        std::string error;
        if (!resources.open(copy.path(), error)) check(false, "the volume itself is whole: " + error);
        for (const std::string& name : pages) {
            funk::ui::Page page(resources, name);
            if (!page.ok()) {
                if (page.error().empty()) check(false, name + ": no message");
                continue;
            }
            funk::ui::Canvas canvas(640, 480);
            page.draw(canvas);
            for (int step = 0; step < 4; ++step) page.step({step * 100, step * 80, step & 3, true});
        }
    }
}
