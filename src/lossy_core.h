#ifndef IC_LOSSY_CORE_H
#define IC_LOSSY_CORE_H

// lossy_core.h -- STUB (Part III, owner: António). Transform and quantization of the lossy codec.
//
// This placeholder only lets the whole lossy pipeline run end to end: there is NO colour
// conversion and NO DCT here (the "transform" copies the block), and the quantization step
// is a simple guess. António replaces the bodies, keeping the same function signatures.

#include "image_io.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ic {

using DPlane = std::vector<double>;  // one channel, row-major, rows x cols

/// Image -> planes ready for the DCT (colour conversion; values centred on 0).
inline std::vector<DPlane> forward_color(const Image& img) {
    const size_t n = static_cast<size_t>(img.rows) * img.cols;
    const double mid = std::ldexp(1.0, img.bpp - 1);
    std::vector<DPlane> p(static_cast<size_t>(img.channels), DPlane(n));
    for (size_t i = 0; i < n; ++i)
        for (int ch = 0; ch < img.channels; ++ch) p[ch][i] = img.px[i * img.channels + ch] - mid;
    return p;
}

/// Planes -> image pixels (inverse colour conversion, rounding and clamping to [0, maxval]).
inline void inverse_color(const std::vector<DPlane>& p, Image& img) {
    const size_t n = static_cast<size_t>(img.rows) * img.cols;
    const double mid = std::ldexp(1.0, img.bpp - 1);
    img.px.resize(img.samples());
    for (size_t i = 0; i < n; ++i)
        for (int ch = 0; ch < img.channels; ++ch) {
            const double v = std::round(p[ch][i] + mid);
            img.px[i * img.channels + ch] = static_cast<uint16_t>(std::clamp(v, 0.0, static_cast<double>(img.maxval)));
        }
}

/// 8x8 forward and inverse DCT (raster order). STUB: identity.
inline void dct8x8(const double in[64], double out[64]) { for (int i = 0; i < 64; ++i) out[i] = in[i]; }
inline void idct8x8(const double in[64], double out[64]) { for (int i = 0; i < 64; ++i) out[i] = in[i]; }

/// Quantization step for quality 1..100 (higher quality -> smaller step).
inline double quality_to_step(int quality, int bpp) {
    return std::ldexp(1.0, bpp - 8) * (101 - quality) / 4.0;
}

inline int32_t quantize(double coef, double step) { return static_cast<int32_t>(std::lround(coef / step)); }
inline double dequantize(int32_t q, double step) { return q * step; }

}  // namespace ic

#endif  // IC_LOSSY_CORE_H
