#include "data/lzo.h"

namespace funk {
namespace {

class Stream {
public:
    Stream(Blob in, std::vector<std::uint8_t>& out) : in_(in.data), in_end_(in.data + in.size), out_(out) {}

    LzoResult error() const { return error_; }
    bool failed() const { return error_ != LzoResult::Ok; }
    bool input_left() const { return in_ != in_end_; }
    std::size_t written() const { return pos_; }
    unsigned peek() const { return in_ < in_end_ ? *in_ : 0; }

    unsigned byte() {
        if (in_ >= in_end_) {
            error_ = LzoResult::InputOverrun;
            return 0;
        }
        return *in_++;
    }

    // A length field: non-zero is the length, zero adds 255 for every zero byte that follows, then the next byte.
    unsigned length(unsigned field, unsigned base) {
        if (field) return field;
        unsigned result = base;
        unsigned b = 0;
        while ((b = byte()) == 0 && !failed()) result += 255;
        return result + b;
    }

    void literals(unsigned count) {
        if (count > static_cast<std::size_t>(in_end_ - in_)) {
            error_ = LzoResult::InputOverrun;
        } else if (count > out_.size() - pos_) {
            error_ = LzoResult::OutputOverrun;
        } else {
            while (count--) out_[pos_++] = *in_++;
        }
    }

    // Byte by byte on purpose: a match may overlap the bytes it produces.
    void match(unsigned distance, unsigned count) {
        if (distance > pos_) {
            error_ = LzoResult::LookbehindOverrun;
        } else if (count > out_.size() - pos_) {
            error_ = LzoResult::OutputOverrun;
        } else {
            std::size_t from = pos_ - distance;
            while (count--) out_[pos_++] = out_[from++];
        }
    }

private:
    const std::uint8_t* in_;
    const std::uint8_t* in_end_;
    std::vector<std::uint8_t>& out_;
    std::size_t pos_ = 0;
    LzoResult error_ = LzoResult::Ok;
};

}  // namespace

LzoResult lzo1x_decompress(Blob in, std::vector<std::uint8_t>& out, std::size_t& written) {
    Stream s(in, out);
    // literals copied by the last instruction: 0, 1 to 3, or 4 for a longer run
    unsigned state = 0;
    if (s.peek() > 17) {
        const unsigned count = s.byte() - 17;
        s.literals(count);
        state = count < 4 ? count : 4;
    }

    while (!s.failed()) {
        unsigned op = s.byte();
        unsigned distance = 0;
        unsigned count = 0;
        if (op < 16) {
            if (state == 0) {
                s.literals(s.length(op, 15) + 3);  // a run of literals
                state = 4;
                continue;
            }
            // a short match: two bytes right after literals, three after a longer run
            distance = (s.byte() << 2) + (op >> 2) + (state == 4 ? 2049 : 1);
            count = state == 4 ? 3 : 2;
        } else if (op < 32) {
            // a far match, or the end of the stream
            count = s.length(op & 7, 7) + 2;
            const unsigned low = s.byte();
            const unsigned field = low | (s.byte() << 8);
            distance = 16384 + ((op & 8) << 11) + (field >> 2);
            if (distance == 16384) break;
            op = low;
        } else if (op < 64) {
            count = s.length(op & 31, 31) + 2;
            const unsigned low = s.byte();
            distance = ((low | (s.byte() << 8)) >> 2) + 1;
            op = low;
        } else {
            // a near match of 3 to 8 bytes
            count = op < 128 ? 3 + ((op >> 5) & 1) : 5 + ((op >> 5) & 3);
            distance = (s.byte() << 3) + ((op >> 2) & 7) + 1;
        }
        if (s.failed()) break;
        s.match(distance, count);
        state = op & 3;  // the two low bits count the literals that follow
        s.literals(state);
    }

    written = s.written();
    if (s.failed()) return s.error();
    return s.input_left() ? LzoResult::InputNotConsumed : LzoResult::Ok;
}

const char* to_string(LzoResult result) {
    switch (result) {
        case LzoResult::Ok:
            return "ok";
        case LzoResult::InputOverrun:
            return "input overrun";
        case LzoResult::OutputOverrun:
            return "output overrun";
        case LzoResult::LookbehindOverrun:
            return "lookbehind overrun";
        case LzoResult::InputNotConsumed:
            return "input not consumed";
    }
    return "?";
}

}  // namespace funk
