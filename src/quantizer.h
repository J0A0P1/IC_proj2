#ifndef IC_QUANTIZER_H
#define IC_QUANTIZER_H

// Uniform scalar quantization of the image samples (Part I, item 2), ic_notas.pdf section 1.1.2.
//
// An image whose samples need B bits has values in [0, 2^B). With b bits that range is split
// into 2^b cells of width delta = 2^B / 2^b = 2^(B-b), and every sample of cell k is replaced
// by the middle of the cell, l_k = delta/2 + k delta.

#include "image_io.h"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <string>

namespace ic {

/// Bits needed for the largest value of the image: 255 -> 8, 4095 -> 12, 100 -> 7.
inline int sample_bits(const Image& img) { return std::bit_width(img.maxval); }

/// The level of sample x when the cells have width delta = 2^shift. Never above maxval.
inline uint16_t quantize_sample(uint32_t x, int shift, uint32_t maxval) {
    const uint32_t delta = 1u << shift;
    const uint32_t cell = x >> shift;                  // k = floor(x / delta)
    const uint32_t level = cell * delta + delta / 2;   // middle of the cell (x itself if delta = 1)
    return static_cast<uint16_t>(std::min(level, maxval));
}

/// Reduces every sample (every channel) to at most 2^bits levels, 1 <= bits <= img.bpp.
/// The format, size and bpp of the image stay the same.
inline void uniform_quantize(Image& img, int bits) {
    if (bits < 1 || bits > img.bpp)
        throw ImageError("the number of bits must be between 1 and " + std::to_string(img.bpp));
    const int shift = std::max(0, sample_bits(img) - bits);  // 0: the image already fits in `bits`
    for (uint16_t& x : img.px) x = quantize_sample(x, shift, img.maxval);
}

}  // namespace ic

#endif  // IC_QUANTIZER_H
