#ifndef IC_METRICS_H
#define IC_METRICS_H

// Error between an image and its original (Part I, item 3; also used to evaluate the lossy codec).
//
//   MSE  = (1/N) sum (x - y)^2
//   PSNR = 10 log10(peak^2 / MSE) dB, peak = maxval of the original (255 for 8 bits)

#include "image_io.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace ic {

struct Error {
    uint32_t max_abs = 0;
    double mse = 0.0;
};

/// Throws ImageError unless the two images have the same size, channels and maxval.
inline void check_comparable(const Image& a, const Image& b) {
    if (a.rows != b.rows || a.cols != b.cols) throw ImageError("the images have different sizes");
    if (a.channels != b.channels) throw ImageError("the images have a different number of channels");
    if (a.maxval != b.maxval) throw ImageError("the images have different maximum values");
}

/// Error of channel ch (0, 1, 2), or of all the samples when ch = -1.
inline Error channel_error(const Image& a, const Image& b, int ch = -1) {
    check_comparable(a, b);
    const size_t first = ch < 0 ? 0 : static_cast<size_t>(ch);
    const size_t step = ch < 0 ? 1 : static_cast<size_t>(a.channels);
    Error e;
    double sum = 0.0;
    size_t n = 0;
    for (size_t i = first; i < a.px.size(); i += step, ++n) {
        const int64_t diff = int64_t{a.px[i]} - int64_t{b.px[i]};
        const auto abs_diff = static_cast<uint32_t>(diff < 0 ? -diff : diff);
        e.max_abs = std::max(e.max_abs, abs_diff);
        sum += static_cast<double>(diff * diff);
    }
    e.mse = sum / static_cast<double>(n);
    return e;
}

/// PSNR in dB; infinite when there is no error.
inline double psnr_from_mse(double mse, uint32_t peak) {
    if (mse == 0.0) return std::numeric_limits<double>::infinity();
    return 10.0 * std::log10(static_cast<double>(peak) * peak / mse);
}

inline uint32_t max_abs_error(const Image& a, const Image& b) { return channel_error(a, b).max_abs; }
inline double mse(const Image& a, const Image& b) { return channel_error(a, b).mse; }
inline double psnr(const Image& original, const Image& other) {
    return psnr_from_mse(mse(original, other), original.maxval);
}

}  // namespace ic

#endif  // IC_METRICS_H
