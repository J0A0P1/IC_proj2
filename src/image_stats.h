#ifndef IC_IMAGE_STATS_H
#define IC_IMAGE_STATS_H

// Histograms and first-order entropy of one image channel (Part I, item 1).

#include "image_io.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace ic {

/// Bits lo..hi (0 = least significant) of every sample of channel ch, row by row.
inline std::vector<int> channel_values(const Image& img, int ch, int lo, int hi) {
    const uint32_t mask = (1u << (hi - lo + 1)) - 1;  // hi - lo + 1 ones
    const size_t n = static_cast<size_t>(img.rows) * img.cols;
    std::vector<int> v(n);
    for (size_t i = 0; i < n; ++i)
        v[i] = static_cast<int>((static_cast<uint32_t>(img.px[i * img.channels + ch]) >> lo) & mask);
    return v;
}

/// Number of occurrences of every integer in [first, first + count.size()).
struct Histogram {
    int first = 0;
    std::vector<uint64_t> count;

    Histogram(int lowest, int highest) : first(lowest), count(static_cast<size_t>(highest - lowest) + 1, 0) {}
    void add(int value) { ++count[static_cast<size_t>(value - first)]; }
    uint64_t count_of(int value) const { return count[static_cast<size_t>(value - first)]; }
    uint64_t total() const {
        uint64_t t = 0;
        for (uint64_t c : count) t += c;
        return t;
    }
};

/// Histogram of the values themselves, which are in [0, max_value].
inline Histogram value_histogram(const std::vector<int>& v, int max_value) {
    Histogram h(0, max_value);
    for (int x : v) h.add(x);
    return h;
}

/// Histogram of x(r,c) - x(r,c-1), in [-max_value, max_value]. The first column has no left neighbour.
inline Histogram horizontal_histogram(const std::vector<int>& v, int rows, int cols, int max_value) {
    Histogram h(-max_value, max_value);
    for (int r = 0; r < rows; ++r)
        for (int c = 1; c < cols; ++c) {
            const size_t i = static_cast<size_t>(r) * cols + c;
            h.add(v[i] - v[i - 1]);
        }
    return h;
}

/// Histogram of x(r,c) - x(r-1,c), in [-max_value, max_value]. The first row has no upper neighbour.
inline Histogram vertical_histogram(const std::vector<int>& v, int rows, int cols, int max_value) {
    Histogram h(-max_value, max_value);
    for (int r = 1; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            const size_t i = static_cast<size_t>(r) * cols + c;
            h.add(v[i] - v[i - cols]);
        }
    return h;
}

/// First-order entropy, H = -sum p log2 p, in bits per symbol. Values that never occur add nothing.
inline double entropy(const Histogram& h) {
    const double total = static_cast<double>(h.total());
    double sum = 0.0;
    for (uint64_t c : h.count) {
        if (c == 0) continue;
        const double p = static_cast<double>(c) / total;
        sum -= p * std::log2(p);
    }
    return sum;
}

}  // namespace ic

#endif  // IC_IMAGE_STATS_H
