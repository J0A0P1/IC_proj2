#ifndef IC_LOSSY_CODEC_H
#define IC_LOSSY_CODEC_H

// Lossy image codec (Part III, item 6): the glue between the transform/quantization
// (lossy_core.h) and the entropy coding (lossy_entropy.h).
//
// Encoder, for each plane:
//   split into 8x8 blocks (the last row/column of blocks is completed by repeating the
//   border pixels) -> DCT -> quantize with the step of the quality -> BlockCoder
// Decoder: the same steps in reverse; the padding is cut off at the end.
//
// Compressed file: image header (image_header.h, magic "ICY2"), quality 8 bits, then the
// blocks of plane 0 (row by row), plane 1, plane 2.

#include "bit_stream.h"
#include "image_header.h"
#include "image_io.h"
#include "lossy_core.h"
#include "lossy_entropy.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace ic {

inline constexpr char kLossyMagic[4] = {'I', 'C', 'Y', '2'};

inline std::vector<uint8_t> lossy_encode(const Image& img, int quality) {
    BitWriter w;
    write_image_header(w, kLossyMagic, img);
    w.write_bits(static_cast<uint32_t>(quality), 8);
    const double step = quality_to_step(quality, img.bpp);

    for (const DPlane& p : forward_color(img)) {
        BlockCoder coder;
        for (int br = 0; br < img.rows; br += 8)
            for (int bc = 0; bc < img.cols; bc += 8) {
                double block[64], coef[64];
                for (int y = 0; y < 8; ++y)
                    for (int x = 0; x < 8; ++x) {  // outside the image: repeat the border pixel
                        const int r = std::min(br + y, img.rows - 1), c = std::min(bc + x, img.cols - 1);
                        block[y * 8 + x] = p[static_cast<size_t>(r) * img.cols + c];
                    }
                dct8x8(block, coef);
                BlockCoder::Block q;
                for (int i = 0; i < 64; ++i) q[i] = quantize(coef[i], step);
                coder.encode(w, q);
            }
    }
    w.finish();
    return w.bytes();
}

inline Image lossy_decode(const std::vector<uint8_t>& data) {
    BitReader r(data);
    Image img = read_image_header(r, kLossyMagic);
    const int quality = static_cast<int>(r.read_bits(8));
    if (quality < 1 || quality > 100) throw CodecError("corrupt file header");
    const double step = quality_to_step(quality, img.bpp);

    std::vector<DPlane> planes(static_cast<size_t>(img.channels), DPlane(static_cast<size_t>(img.rows) * img.cols));
    for (DPlane& p : planes) {
        BlockCoder coder;
        for (int br = 0; br < img.rows; br += 8)
            for (int bc = 0; bc < img.cols; bc += 8) {
                BlockCoder::Block q;
                coder.decode(r, q);
                double coef[64], block[64];
                for (int i = 0; i < 64; ++i) coef[i] = dequantize(q[i], step);
                idct8x8(coef, block);
                for (int y = 0; y < 8 && br + y < img.rows; ++y)  // keep only the pixels inside the image
                    for (int x = 0; x < 8 && bc + x < img.cols; ++x)
                        p[static_cast<size_t>(br + y) * img.cols + bc + x] = block[y * 8 + x];
            }
    }
    inverse_color(planes, img);
    return img;
}

}  // namespace ic

#endif  // IC_LOSSY_CODEC_H
