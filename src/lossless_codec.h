#ifndef IC_LOSSLESS_CODEC_H
#define IC_LOSSLESS_CODEC_H

// Lossless image codec (Part II, item 4): predictive coding (ic_notas.pdf, chapter 6).
//
// For each pixel x, in raster-scan order (left to right, top to bottom):
//   1. predict x from neighbours already coded:     c b d
//                                                   a x
//   2. residual  e = x - prediction                 (small numbers in natural images)
//   3. code e with a Golomb code (golomb.h); k comes from the mean of the residuals
//      already coded in the same context
//
// Predictors: MED of JPEG-LS (eq. 6.6) or one of the 7 predictors of lossless JPEG
// (eq. 6.5). By default the encoder tries the 8 and keeps the smallest file (as the book
// suggests in 6.3.1); the number of the predictor goes in the file.
// Context: the local activity g = |a - c| + |b - c| + |b - d| tells if the pixel is in
// a smooth region (small residuals) or near an edge (large residuals). Residuals of
// each activity class get their own k.
// Colour (PPM): RGB is converted to YCoCg-R, which removes most of the correlation
// between R, G and B and is exactly invertible with integers.
//
// Neighbours outside the image: first row -> a, b, c, d are all the pixel on the
// left; first column -> a and c are the pixel above; last column -> d = b;
// first pixel -> 0.
//
// Compressed file: image header (image_header.h, magic "ICL2"), the options
// (predictor 8 bits, colour 8 bits, use_context 1 bit), then the planes one after
// the other.

#include "bit_stream.h"
#include "golomb.h"
#include "image_header.h"
#include "image_io.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace ic {

inline constexpr char kLosslessMagic[4] = {'I', 'C', 'L', '2'};

struct LosslessOptions {
    int predictor = -1;        // 0 = MED (JPEG-LS), 1..7 = lossless JPEG, -1 = try all, keep the best
    int color = 1;             // PPM: 0 = RGB, 1 = YCoCg-R
    bool use_context = true;   // false = one k for the whole plane (experiment)
};

// ---------------------------------------------------------------------------
// Colour transform. A plane is one channel of the image as int32 values.

using Plane = std::vector<int32_t>;

inline std::vector<Plane> split_planes(const Image& img, int color) {
    const size_t n = static_cast<size_t>(img.rows) * img.cols;
    std::vector<Plane> p(static_cast<size_t>(img.channels), Plane(n));
    for (size_t i = 0; i < n; ++i) {
        if (img.channels == 1) {
            p[0][i] = img.px[i];
        } else if (color == 0) {
            for (int ch = 0; ch < 3; ++ch) p[ch][i] = img.px[3 * i + ch];
        } else {  // YCoCg-R (lifting steps; >> 1 is division by 2 rounded down)
            const int32_t r = img.px[3 * i], g = img.px[3 * i + 1], b = img.px[3 * i + 2];
            const int32_t co = r - b;
            const int32_t t = b + (co >> 1);
            const int32_t cg = g - t;
            const int32_t y = t + (cg >> 1);
            p[0][i] = y;
            p[1][i] = co;
            p[2][i] = cg;
        }
    }
    return p;
}

inline void merge_planes(const std::vector<Plane>& p, int color, Image& img) {
    const size_t n = static_cast<size_t>(img.rows) * img.cols;
    img.px.resize(img.samples());
    for (size_t i = 0; i < n; ++i) {
        if (img.channels == 1) {
            img.px[i] = static_cast<uint16_t>(p[0][i]);
        } else if (color == 0) {
            for (int ch = 0; ch < 3; ++ch) img.px[3 * i + ch] = static_cast<uint16_t>(p[ch][i]);
        } else {  // the same steps in reverse order
            const int32_t y = p[0][i], co = p[1][i], cg = p[2][i];
            const int32_t t = y - (cg >> 1);
            const int32_t g = cg + t;
            const int32_t b = t - (co >> 1);
            const int32_t r = b + co;
            img.px[3 * i] = static_cast<uint16_t>(r);
            img.px[3 * i + 1] = static_cast<uint16_t>(g);
            img.px[3 * i + 2] = static_cast<uint16_t>(b);
        }
    }
}

// ---------------------------------------------------------------------------
// Prediction

inline int32_t predict(int predictor, int32_t a, int32_t b, int32_t c) {
    switch (predictor) {
        case 1: return a;
        case 2: return b;
        case 3: return c;
        case 4: return a + b - c;
        case 5: return a + (b - c) / 2;
        case 6: return b + (a - c) / 2;
        case 7: return (a + b) / 2;
        default:  // MED: picks a, b or a + b - c depending on where the edge is
            if (c >= std::max(a, b)) return std::min(a, b);
            if (c <= std::min(a, b)) return std::max(a, b);
            return a + b - c;
    }
}

struct Neighbours {
    int32_t a, b, c, d;
};

inline Neighbours neighbours(const Plane& p, int cols, int row, int col) {
    const auto at = [&](int r, int c) { return p[static_cast<size_t>(r) * cols + c]; };
    Neighbours n{};
    if (row == 0) {
        n.a = col > 0 ? at(0, col - 1) : 0;
        n.b = n.c = n.d = n.a;
    } else {
        n.b = at(row - 1, col);
        n.a = col > 0 ? at(row, col - 1) : n.b;
        n.c = col > 0 ? at(row - 1, col - 1) : n.b;
        n.d = col + 1 < cols ? at(row - 1, col + 1) : n.b;
    }
    return n;
}

/// Activity class 0..kClasses-1: the number of bits of g = |a-c| + |b-c| + |b-d|.
/// (Tried instead: the 729 contexts of three quantized gradients plus a bias correction,
/// as in JPEG-LS -- 1 to 2.5 % smaller files, 50 % slower; results/roundtrip_simples_ctx729.txt.)
inline constexpr int kClasses = 20;
inline int activity_class(const Neighbours& n) {
    const auto g = static_cast<uint32_t>(std::abs(n.a - n.c) + std::abs(n.b - n.c) + std::abs(n.b - n.d));
    return std::min(kClasses - 1, static_cast<int>(std::bit_width(g)));
}

// ---------------------------------------------------------------------------
// Encoder and decoder

inline std::vector<uint8_t> lossless_encode(const Image& img, const LosslessOptions& opt) {
    if (opt.predictor < 0) {  // ic_notas 6.3.1: when time allows, test every predictor and keep the best
        std::vector<uint8_t> best;
        for (int p = 0; p <= 7; ++p) {
            LosslessOptions o = opt;
            o.predictor = p;
            std::vector<uint8_t> data = lossless_encode(img, o);
            if (best.empty() || data.size() < best.size()) best = std::move(data);
        }
        return best;
    }
    BitWriter w;
    write_image_header(w, kLosslessMagic, img);
    w.write_bits(static_cast<uint32_t>(opt.predictor), 8);
    w.write_bits(static_cast<uint32_t>(opt.color), 8);
    w.write_bit(opt.use_context ? 1 : 0);

    for (const Plane& p : split_planes(img, opt.color)) {
        std::array<AdaptiveK, kClasses> ks{};  // one Golomb k per context, new for every plane
        for (int row = 0; row < img.rows; ++row)
            for (int col = 0; col < img.cols; ++col) {
                const Neighbours n = neighbours(p, img.cols, row, col);
                const int32_t e = p[static_cast<size_t>(row) * img.cols + col] - predict(opt.predictor, n.a, n.b, n.c);
                AdaptiveK& ak = ks[opt.use_context ? activity_class(n) : 0];
                const uint32_t u = to_unsigned(e);
                golomb_encode(w, u, ak.k());
                ak.update(u);
            }
    }
    w.finish();
    return w.bytes();
}

inline Image lossless_decode(const std::vector<uint8_t>& data) {
    BitReader r(data);
    Image img = read_image_header(r, kLosslessMagic);
    LosslessOptions opt;
    opt.predictor = static_cast<int>(r.read_bits(8));
    opt.color = static_cast<int>(r.read_bits(8));
    opt.use_context = r.read_bit() == 1;
    if (opt.predictor > 7 || opt.color > 1) throw CodecError("corrupt file header");

    std::vector<Plane> planes(static_cast<size_t>(img.channels), Plane(static_cast<size_t>(img.rows) * img.cols));
    for (Plane& p : planes) {
        std::array<AdaptiveK, kClasses> ks{};
        for (int row = 0; row < img.rows; ++row)
            for (int col = 0; col < img.cols; ++col) {
                const Neighbours n = neighbours(p, img.cols, row, col);  // already decoded pixels
                AdaptiveK& ak = ks[opt.use_context ? activity_class(n) : 0];
                const uint32_t u = golomb_decode(r, ak.k());
                ak.update(u);
                p[static_cast<size_t>(row) * img.cols + col] = predict(opt.predictor, n.a, n.b, n.c) + to_signed(u);
            }
    }
    merge_planes(planes, opt.color, img);
    return img;
}

}  // namespace ic

#endif  // IC_LOSSLESS_CODEC_H
