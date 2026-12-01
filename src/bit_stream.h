#ifndef IC_BIT_STREAM_H
#define IC_BIT_STREAM_H

// Bit stream: writing and reading individual bits.
//
// A file is made of bytes (8 bits), but codes like Golomb produce codewords of
// any number of bits. BitWriter collects bits one at a time and, every time 8
// bits are ready, stores them as one byte. BitReader does the opposite.
//
// Order: the first bit written becomes the most significant bit (MSB) of the
// first byte. Example: write_bit(1), write_bit(0), write_bit(1) and finish()
// gives the byte 10100000 (the last 5 bits are padding zeros).

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace ic {

/// A compressed file that is not ours or is cut short.
class CodecError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class BitWriter {
public:
    /// Appends one bit (0 or 1).
    void write_bit(int bit) {
        current_ = static_cast<uint8_t>((current_ << 1) | (bit & 1));  // shift left, put the new bit at the right
        ++count_;
        if (count_ == 8) {  // a full byte
            bytes_.push_back(current_);
            current_ = 0;
            count_ = 0;
        }
    }

    /// Appends the n lowest bits of value, the most significant one first (0 <= n <= 32).
    void write_bits(uint32_t value, int n) {
        for (int i = n - 1; i >= 0; --i) write_bit(static_cast<int>((value >> i) & 1));
    }

    /// Completes the last byte with zero bits. Call once, at the end.
    void finish() {
        while (count_ != 0) write_bit(0);
    }

    const std::vector<uint8_t>& bytes() const { return bytes_; }

private:
    std::vector<uint8_t> bytes_;  // finished bytes
    uint8_t current_ = 0;         // byte being filled
    int count_ = 0;               // bits already in current_ (0..7)
};

class BitReader {
public:
    explicit BitReader(const std::vector<uint8_t>& bytes) : bytes_(bytes) {}

    /// Reads one bit. Throws CodecError past the end of the data.
    int read_bit() {
        if (pos_ >= bytes_.size()) throw CodecError("the compressed file is cut short");
        const int bit = (bytes_[pos_] >> (7 - bit_)) & 1;  // bit_ = 0 is the MSB
        ++bit_;
        if (bit_ == 8) {
            bit_ = 0;
            ++pos_;
        }
        return bit;
    }

    /// Reads n bits (0 <= n <= 32), the most significant one first.
    uint32_t read_bits(int n) {
        uint32_t value = 0;
        for (int i = 0; i < n; ++i) value = (value << 1) | static_cast<uint32_t>(read_bit());
        return value;
    }

private:
    const std::vector<uint8_t>& bytes_;
    size_t pos_ = 0;  // current byte
    int bit_ = 0;     // next bit inside that byte (0 = MSB)
};

}  // namespace ic

#endif  // IC_BIT_STREAM_H
