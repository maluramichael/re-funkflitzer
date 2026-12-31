#include "data/avi.h"
#include "re/ci_path.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>

namespace funk {
namespace {

constexpr std::uint32_t fourcc(char a, char b, char c, char d) {
    return static_cast<std::uint32_t>(static_cast<std::uint8_t>(a)) |
           static_cast<std::uint32_t>(static_cast<std::uint8_t>(b)) << 8 |
           static_cast<std::uint32_t>(static_cast<std::uint8_t>(c)) << 16 |
           static_cast<std::uint32_t>(static_cast<std::uint8_t>(d)) << 24;
}

constexpr std::uint32_t kRiff = fourcc('R', 'I', 'F', 'F');
constexpr std::uint32_t kList = fourcc('L', 'I', 'S', 'T');
constexpr std::uint32_t kAvi = fourcc('A', 'V', 'I', ' ');
constexpr std::uint32_t kHdrl = fourcc('h', 'd', 'r', 'l');
constexpr std::uint32_t kStrl = fourcc('s', 't', 'r', 'l');
constexpr std::uint32_t kStrh = fourcc('s', 't', 'r', 'h');
constexpr std::uint32_t kStrf = fourcc('s', 't', 'r', 'f');
constexpr std::uint32_t kMovi = fourcc('m', 'o', 'v', 'i');
constexpr std::uint32_t kRec = fourcc('r', 'e', 'c', ' ');
constexpr std::uint32_t kVids = fourcc('v', 'i', 'd', 's');
constexpr std::uint32_t kAuds = fourcc('a', 'u', 'd', 's');
constexpr std::uint32_t kCvid = fourcc('c', 'v', 'i', 'd');

constexpr int kMaxSize = 2048;  // a film side beyond this is not a film of this game
constexpr std::uint32_t kMaxSampleRate = 192000;
constexpr int kMaxStrips = 32;  // as many as the reference decoder takes

std::uint32_t le16(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) | static_cast<std::uint32_t>(p[1]) << 8;
}
std::uint32_t le32(const std::uint8_t* p) {
    return le16(p) | le16(p + 2) << 16;
}
std::uint32_t be16(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) << 8 | p[1];
}
std::uint32_t be32(const std::uint8_t* p) {
    return be16(p) << 16 | be16(p + 2);
}

// A RIFF chunk: tag, size and where its data starts. Chunks are padded to an even size.
struct Chunk {
    std::uint32_t tag = 0;
    std::uint32_t size = 0;
    std::size_t data = 0;
    std::size_t next = 0;
};

// Reads the chunk header at `at`; the data must lie inside [at, end).
bool read_chunk(Blob b, std::size_t at, std::size_t end, Chunk& c) {
    if (end > b.size || at > end || end - at < 8) return false;
    c.tag = le32(b.data + at);
    c.size = le32(b.data + at + 4);
    c.data = at + 8;
    if (c.size > end - c.data) return false;
    c.next = std::min<std::size_t>(end, c.data + c.size + (c.size & 1));
    return true;
}

// What strl says about one stream.
struct Stream {
    std::uint32_t type = 0;
    std::uint32_t handler = 0;
    std::uint32_t scale = 0;
    std::uint32_t rate = 0;
    std::size_t format = 0;  // offset and size of strf
    std::uint32_t format_size = 0;
};

// The two digits of a movi chunk tag ("00dc"), -1 for something else.
int stream_of(std::uint32_t tag) {
    const int tens = static_cast<int>(tag & 0xff) - '0';
    const int ones = static_cast<int>((tag >> 8) & 0xff) - '0';
    if (tens < 0 || tens > 9 || ones < 0 || ones > 9) return -1;
    return tens * 10 + ones;
}

}  // namespace

// Cinepak: a frame is a few strips, each strip carries codebooks of 2x2 pixel vectors and the picture as a grid of 4x4
// blocks that name a vector (V1, drawn doubled) or four of them (V4). Inter blocks may leave the old pixels.
class AviFilm::Cinepak {
public:
    // bits: 24 (YUV codebooks of 6 bytes), 40 (grey, 4 bytes) or 8 (palette indexes, 4 bytes)
    Cinepak(int width, int height, int bits, const std::uint32_t* palette)
        : width_(width),
          height_(height),
          stride_((width + 3) & ~3),
          rows_((height + 3) & ~3),
          bits_(bits),
          pixels_(static_cast<std::size_t>(stride_) * rows_, 0xFF000000u),
          strips_(kMaxStrips) {
        std::memcpy(palette_, palette, sizeof(palette_));
    }

    // An empty chunk is a dropped frame: the picture stays.
    bool decode(const std::uint8_t* d, std::size_t size, std::string& error) {
        if (size == 0) return true;
        if (size < 10) return fail(error, "cinepak frame too short");
        const unsigned flags = d[0];
        const unsigned strips = be16(d + 8);
        if (static_cast<int>(be16(d + 4)) != width_ || static_cast<int>(be16(d + 6)) != height_)
            return fail(error, "cinepak frame size differs from the film");
        if (strips == 0 || strips > kMaxStrips) return fail(error, "cinepak strip count");

        std::size_t at = 10;
        int top = 0;
        for (unsigned i = 0; i < strips; ++i) {
            if (size - at < 12) return fail(error, "cinepak strip cut short");
            const std::size_t length = be16(d + at + 2);
            if (length < 12 || length > size - at) return fail(error, "cinepak strip size");
            // Without bit 0 a strip starts from the codebooks of the strip before it, with bit 0 from its own.
            if (i > 0 && !(flags & 1)) strips_[i] = strips_[i - 1];
            const int bottom = std::min<int>(top + static_cast<int>(be16(d + at + 8)), rows_);
            if (!strip(strips_[i], d + at + 12, d + at + length, top, bottom, error)) return false;
            top = bottom;
            at += length;
        }
        return true;
    }

    // The picture without the padding to a multiple of 4.
    void copy_to(Image& out) const {
        if (out.width != width_ || out.height != height_) out = Image(width_, height_);
        for (int y = 0; y < height_; ++y)
            std::memcpy(&out.pixels[static_cast<std::size_t>(y) * width_],
                        &pixels_[static_cast<std::size_t>(y) * stride_],
                        static_cast<std::size_t>(width_) * sizeof(std::uint32_t));
    }

private:
    struct Entry {
        std::uint32_t px[4];  // 2x2 pixels, row by row
    };
    struct Strip {
        Entry v1[256];
        Entry v4[256];
    };

    static bool fail(std::string& error, const char* why) {
        error = why;
        return false;
    }

    static std::uint8_t clip(int v) { return static_cast<std::uint8_t>(v < 0 ? 0 : v > 255 ? 255 : v); }
    static std::uint32_t rgb(int r, int g, int b) {
        return 0xFF000000u | static_cast<std::uint32_t>(clip(r)) << 16 | static_cast<std::uint32_t>(clip(g)) << 8 |
               clip(b);
    }

    // One codebook entry from its bytes: Y Y Y Y U V, or four grey values or palette indexes.
    Entry entry(const std::uint8_t* p, bool yuv) const {
        Entry e;
        if (yuv) {
            const int u = p[4] < 128 ? p[4] : p[4] - 256;  // signed bytes
            const int v = p[5] < 128 ? p[5] : p[5] - 256;
            for (int i = 0; i < 4; ++i) e.px[i] = rgb(p[i] + v * 2, p[i] - u / 2 - v, p[i] + u * 2);
        } else {
            for (int i = 0; i < 4; ++i) e.px[i] = bits_ == 8 ? palette_[p[i]] : rgb(p[i], p[i], p[i]);
        }
        return e;
    }

    // Chunks 0x20 to 0x27: bit 0 selects an update (a bit mask says which entries follow), bit 1 V1 instead of V4,
    // bit 2 the short entries. A chunk that ends early leaves the rest of the codebook as it was.
    void codebook(Entry* book, unsigned id, const std::uint8_t* p, const std::uint8_t* end) const {
        const std::size_t per = id & 4 ? 4 : 6;
        const bool update = id & 1;
        std::uint32_t flags = 0;
        std::uint32_t mask = 0;
        for (int i = 0; i < 256; ++i) {
            if (update) {
                mask >>= 1;
                if (!mask) {
                    if (static_cast<std::size_t>(end - p) < 4) break;
                    flags = be32(p);
                    p += 4;
                    mask = 0x80000000u;
                }
                if (!(flags & mask)) continue;
            }
            if (static_cast<std::size_t>(end - p) < per) break;
            book[i] = entry(p, per == 6);
            p += per;
        }
    }

    // Chunks 0x30 to 0x32: bit 0 inter (a mask says which blocks are drawn), bit 1 V1 only.
    bool vectors(const Strip& s, unsigned id, const std::uint8_t* p, const std::uint8_t* end, int top, int bottom,
                 std::string& error) {
        const bool inter = id & 1;
        const bool v1_only = id & 2;
        std::uint32_t flags = 0;
        std::uint32_t mask = 0;
        // The next bit of the 32-bit masks, false when the data ends.
        auto bit = [&](bool& set) {
            mask >>= 1;
            if (!mask) {
                if (static_cast<std::size_t>(end - p) < 4) return false;
                flags = be32(p);
                p += 4;
                mask = 0x80000000u;
            }
            set = (flags & mask) != 0;
            return true;
        };
        for (int y = top; y + 4 <= bottom; y += 4) {
            for (int x = 0; x < stride_; x += 4) {
                bool drawn = true;
                bool four = false;
                if (inter && !bit(drawn)) return fail(error, "cinepak vectors cut short");
                if (!drawn) continue;
                if (!v1_only && !bit(four)) return fail(error, "cinepak vectors cut short");
                std::uint32_t* out = &pixels_[static_cast<std::size_t>(y) * stride_ + x];
                if (four) {
                    if (end - p < 4) return fail(error, "cinepak vectors cut short");
                    for (int q = 0; q < 4; ++q) {
                        const Entry& e = s.v4[p[q]];
                        std::uint32_t* o = out + (q >> 1) * 2 * stride_ + (q & 1) * 2;
                        o[0] = e.px[0];
                        o[1] = e.px[1];
                        o[stride_] = e.px[2];
                        o[stride_ + 1] = e.px[3];
                    }
                    p += 4;
                } else {
                    if (end - p < 1) return fail(error, "cinepak vectors cut short");
                    const Entry& e = s.v1[*p++];
                    for (int r = 0; r < 4; ++r, out += stride_) {
                        const std::uint32_t* row = &e.px[(r >> 1) * 2];
                        out[0] = out[1] = row[0];
                        out[2] = out[3] = row[1];
                    }
                }
            }
        }
        return true;
    }

    bool strip(Strip& s, const std::uint8_t* p, const std::uint8_t* end, int top, int bottom, std::string& error) {
        while (end - p >= 4) {
            const unsigned id = p[0];  // the byte behind it is 0
            const std::size_t length = be16(p + 2);
            if (length < 4 || length > static_cast<std::size_t>(end - p)) return fail(error, "cinepak chunk size");
            const std::uint8_t* body = p + 4;
            const std::uint8_t* next = p + length;
            if (id >= 0x20 && id <= 0x27) {
                codebook((id & 2) ? s.v1 : s.v4, id, body, next);
            } else if (id >= 0x30 && id <= 0x32) {
                if (!vectors(s, id, body, next, top, bottom, error)) return false;
            }  // other chunks are skipped
            p = next;
        }
        return true;
    }

    int width_, height_, stride_, rows_, bits_;
    std::uint32_t palette_[256];
    std::vector<std::uint32_t> pixels_;
    std::vector<Strip> strips_;
};

namespace {

using Frames = std::vector<std::pair<std::size_t, std::uint32_t>>;

bool is_kind(std::uint32_t tag, char a, char b) {
    return static_cast<char>((tag >> 16) & 0xff) == a && static_cast<char>(tag >> 24) == b;
}

// The strl lists of hdrl, one Stream each in the order of the stream numbers.
bool read_streams(Blob b, const Chunk& hdrl, std::vector<Stream>& streams, std::string& error) {
    const std::size_t end = hdrl.data + hdrl.size;
    for (std::size_t at = hdrl.data + 4; at < end;) {
        Chunk list;
        if (!read_chunk(b, at, end, list)) {
            error = "header list cut short";
            return false;
        }
        at = list.next;
        if (list.tag != kList || list.size < 4 || le32(b.data + list.data) != kStrl) continue;
        Stream s;
        const std::size_t list_end = list.data + list.size;
        for (std::size_t q = list.data + 4; q < list_end;) {
            Chunk c;
            if (!read_chunk(b, q, list_end, c)) {
                error = "stream list cut short";
                return false;
            }
            q = c.next;
            if (c.tag == kStrh && c.size >= 28) {
                s.type = le32(b.data + c.data);
                s.handler = le32(b.data + c.data + 4);
                s.scale = le32(b.data + c.data + 20);
                s.rate = le32(b.data + c.data + 24);
            } else if (c.tag == kStrf) {
                s.format = c.data;
                s.format_size = c.size;
            }
        }
        streams.push_back(s);
    }
    return true;
}

// The video chunks and the sound in [from, to) of movi, also those inside "rec " lists.
bool read_movi(Blob b, std::size_t from, std::size_t to, int depth, int video, int audio, Frames& frames,
               std::vector<std::int16_t>& sound, std::string& error) {
    for (std::size_t at = from; at < to;) {
        Chunk c;
        if (!read_chunk(b, at, to, c)) {
            error = "movi chunk cut short";
            return false;
        }
        at = c.next;
        if (c.tag == kList) {
            if (c.size >= 4 && le32(b.data + c.data) == kRec && depth < 2 &&
                !read_movi(b, c.data + 4, c.data + c.size, depth + 1, video, audio, frames, sound, error))
                return false;
            continue;
        }
        const int stream = stream_of(c.tag);
        if (stream == video && (is_kind(c.tag, 'd', 'c') || is_kind(c.tag, 'd', 'b'))) {
            frames.emplace_back(c.data, c.size);
        } else if (audio >= 0 && stream == audio && is_kind(c.tag, 'w', 'b')) {
            for (std::uint32_t i = 0; i + 1 < c.size; i += 2)
                sound.push_back(static_cast<std::int16_t>(le16(b.data + c.data + i)));
        }
    }
    return true;
}

// hdrl comes first, movi follows and refers to the streams by number; idx1 behind it is not needed
bool read_lists(Blob b, const Chunk& riff, std::vector<Stream>& streams, Chunk& movi, std::string& error) {
    const std::size_t end = riff.data + riff.size;
    for (std::size_t at = riff.data + 4; at < end;) {
        Chunk c;
        if (!read_chunk(b, at, end, c)) {
            error = "AVI file is cut short";
            return false;
        }
        at = c.next;
        if (c.tag != kList || c.size < 4) continue;
        const std::uint32_t kind = le32(b.data + c.data);
        if (kind == kHdrl && !read_streams(b, c, streams, error)) return false;
        if (kind == kMovi) {
            movi = c;
            return true;
        }
    }
    error = "no movi list";
    return false;
}

// the number of the first stream of that type, -1 if there is none
int first_stream(const std::vector<Stream>& streams, std::uint32_t type) {
    for (std::size_t i = 0; i < streams.size(); ++i) {
        if (streams[i].type == type) return static_cast<int>(i);
    }
    return -1;
}

}  // namespace

AviFilm::AviFilm() = default;
AviFilm::~AviFilm() = default;
AviFilm::AviFilm(AviFilm&&) noexcept = default;
AviFilm& AviFilm::operator=(AviFilm&&) noexcept = default;

bool AviFilm::open(Blob avi, std::string& error) {
    *this = AviFilm();
    bytes_ = avi;
    error.clear();
    if (parse(error)) return true;
    *this = AviFilm();
    return false;
}

bool AviFilm::open(std::vector<std::uint8_t> avi, std::string& error) {
    *this = AviFilm();
    owned_ = std::move(avi);
    bytes_ = {owned_.data(), owned_.size()};  // a move of the film keeps the vector's buffer, so this stays valid
    error.clear();
    if (parse(error)) return true;
    *this = AviFilm();
    return false;
}

bool AviFilm::load(const std::string& path, std::string& error) {
    std::ifstream in(re::ci_path(path), std::ios::binary);
    if (!in) {
        error = "cannot open " + path;
        return false;
    }
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) {
        error = "cannot read " + path;
        return false;
    }
    return open(std::move(bytes), error);
}

void AviFilm::rewind() {
    position_ = 0;
    error_.clear();
    if (width_ > 0) decoder_ = std::make_unique<Cinepak>(width_, height_, bit_count_, palette_);
}

bool AviFilm::next_frame(Image& out) {
    error_.clear();
    if (!decoder_ || position_ >= frame_count()) return false;
    const auto& [offset, size] = frames_[static_cast<std::size_t>(position_)];
    if (!decoder_->decode(bytes_.data + offset, size, error_)) return false;
    ++position_;
    decoder_->copy_to(out);
    return true;
}

bool AviFilm::parse(std::string& error) {
    if (bytes_.size < 12 || le32(bytes_.data) != kRiff || le32(bytes_.data + 8) != kAvi) {
        error = "not an AVI file";
        return false;
    }
    Chunk riff;
    if (!read_chunk(bytes_, 0, bytes_.size, riff)) {
        error = "AVI file is cut short";
        return false;
    }
    std::vector<Stream> streams;
    Chunk movi;
    if (!read_lists(bytes_, riff, streams, movi, error)) return false;

    const int video = first_stream(streams, kVids);
    const int audio = first_stream(streams, kAuds);
    if (video < 0) {
        error = "no video stream";
        return false;
    }
    const Stream& v = streams[static_cast<std::size_t>(video)];
    if (v.handler != kCvid) {
        error = "the video is not Cinepak";
        return false;
    }
    if (v.format_size < 40 || v.scale == 0 || v.rate == 0) {
        error = "bad video header";
        return false;
    }
    if (!read_video_format(v.format, v.format_size, error)) return false;
    fps_ = static_cast<double>(v.rate) / v.scale;
    if (audio >= 0) {
        const Stream& a = streams[static_cast<std::size_t>(audio)];
        if (!read_audio_format(a.format, a.format_size, error)) return false;
    }

    if (!read_movi(bytes_, movi.data + 4, movi.data + movi.size, 0, video, audio, frames_, audio_, error)) return false;
    if (frames_.empty()) {
        error = "no video frames";
        return false;
    }
    rewind();
    return true;
}

// BITMAPINFOHEADER: size, width, height (negative: top down), planes, bits, compression, ..., colors used
bool AviFilm::read_video_format(std::size_t format, std::uint32_t format_size, std::string& error) {
    const std::uint8_t* bih = bytes_.data + format;
    const std::uint32_t header_size = le32(bih);
    const std::int32_t w = static_cast<std::int32_t>(le32(bih + 4));
    const std::int32_t h = static_cast<std::int32_t>(le32(bih + 8));
    bit_count_ = static_cast<int>(le16(bih + 14));
    if (w <= 0 || w > kMaxSize || h == 0 || h < -kMaxSize || h > kMaxSize || header_size < 40 ||
        header_size > format_size) {
        error = "bad video size";
        return false;
    }
    const int rows = h < 0 ? -h : h;
    if (bit_count_ != 24 && bit_count_ != 40 && bit_count_ != 8) {
        error = "unsupported Cinepak depth";
        return false;
    }
    if (bit_count_ == 8) {
        // the palette (blue, green, red, spare) follows the header; entries beyond it stay black
        const std::uint32_t used = std::min<std::uint32_t>(le32(bih + 32) ? le32(bih + 32) : 256, 256);
        for (std::uint32_t i = 0; i < used && static_cast<std::size_t>(header_size) + (i + 1) * 4 <= format_size; ++i) {
            const std::uint8_t* c = bih + header_size + i * 4;
            palette_[i] =
                0xFF000000u | static_cast<std::uint32_t>(c[2]) << 16 | static_cast<std::uint32_t>(c[1]) << 8 | c[0];
        }
    }
    width_ = w;
    height_ = rows;
    return true;
}

// WAVEFORMATEX: tag, channels, rate, bytes per second, block align, bits
bool AviFilm::read_audio_format(std::size_t format, std::uint32_t format_size, std::string& error) {
    if (format_size < 16) {
        error = "bad audio header";
        return false;
    }
    const std::uint8_t* wf = bytes_.data + format;
    if (le16(wf) != 1 || le16(wf + 14) != 16 || le16(wf + 2) < 1 || le16(wf + 2) > 8 || le32(wf + 4) == 0) {
        error = "the sound is not 16-bit PCM";
        return false;
    }
    if (le32(wf + 4) > kMaxSampleRate) {
        error = "sample rate of the sound";
        return false;
    }
    audio_channels_ = static_cast<int>(le16(wf + 2));
    audio_rate_ = static_cast<int>(le32(wf + 4));
    return true;
}

}  // namespace funk
