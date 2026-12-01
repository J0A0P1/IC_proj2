#ifndef IC_GOLOMB_H
#define IC_GOLOMB_H

// Golomb code (ic_notas.pdf, section 5.1.7) with m = 2^k, also called Rice code.
//
// A non-negative integer n is split into
//   q = n / m   (quotient)   -> unary code: q zeros followed by a one
//   r = n % m   (remainder)  -> binary code with k bits (m = 2^k, so no truncated binary is needed)
// Example 5.5 of the book: n = 11, m = 4 (k = 2): q = 2, r = 3 -> "001" + "11".
//
// Residuals can be negative, so they are first mapped to non-negative integers:
//   0, -1, 1, -2, 2, ...  ->  0, 1, 2, 3, 4, ...
//
// The best k depends on the size of the values: k is chosen so that 2^k is close
// to their mean, and this mean is measured on the values already coded
// (AdaptiveK). The decoder sees the same values, so it computes the same k and
// nothing about k has to be stored in the file.

#include "bit_stream.h"

#include <cstdint>

namespace ic {

/// 0, -1, 1, -2, 2, ... -> 0, 1, 2, 3, 4, ...
inline uint32_t to_unsigned(int32_t e) {
    return e >= 0 ? 2u * static_cast<uint32_t>(e) : 2u * static_cast<uint32_t>(-e) - 1u;
}

/// The inverse of to_unsigned.
inline int32_t to_signed(uint32_t u) {
    return (u % 2 == 0) ? static_cast<int32_t>(u / 2) : -static_cast<int32_t>((u + 1) / 2);
}

// A quotient this large means a value far above what k expects: it is sent as
// kEscape zeros followed by the value in 32 bits, so a codeword never gets huge.
inline constexpr uint32_t kEscape = 32;

inline void golomb_encode(BitWriter& w, uint32_t n, int k) {
    const uint32_t q = n >> k;  // n / 2^k
    if (q < kEscape) {
        for (uint32_t i = 0; i < q; ++i) w.write_bit(0);  // unary code of q
        w.write_bit(1);
        w.write_bits(n, k);  // remainder: the k lowest bits of n
    } else {
        for (uint32_t i = 0; i < kEscape; ++i) w.write_bit(0);
        w.write_bits(n, 32);
    }
}

inline uint32_t golomb_decode(BitReader& r, int k) {
    uint32_t q = 0;
    while (q < kEscape && r.read_bit() == 0) ++q;  // count zeros up to the one
    if (q == kEscape) return r.read_bits(32);
    return (q << k) | r.read_bits(k);  // n = q * 2^k + r
}

/// Chooses k from the mean of the values coded so far.
class AdaptiveK {
public:
    /// The smallest k with 2^k >= mean / 2, i.e. count * 2^(k+1) >= sum.
    /// (For a geometric distribution the best Golomb m is about 0.7 x mean; for mapped
    /// residuals mean / 2 is the mean of |e|, the same rule as JPEG-LS.)
    int k() const {
        int k = 0;
        while (k < 31 && (static_cast<uint64_t>(count_) << (k + 1)) < sum_) ++k;
        return k;
    }

    /// Adds a value just coded. Every kWindow values the sums are halved, so the
    /// mean follows the recent values (images change from region to region).
    void update(uint32_t n) {
        sum_ += n;
        ++count_;
        if (count_ == kWindow) {
            sum_ /= 2;
            count_ /= 2;
        }
    }

private:
    static constexpr uint32_t kWindow = 32;
    uint64_t sum_ = 4;  // start as if a few small values had been seen
    uint32_t count_ = 1;
};

}  // namespace ic

#endif  // IC_GOLOMB_H
