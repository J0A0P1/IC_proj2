#ifndef IC_LOSSY_CODEC_H
#define IC_LOSSY_CODEC_H

// Lossy image codec (Part III, item 6): the glue between the transform/quantization
// (lossy_core.h) and the entropy coding (lossy_entropy.h).
//
// Encoder, for each plane:
//   split into 8x8 blocks (the last row/column of blocks is completed by repeating the
//   border pixels) -> DCT -> quantize with the step of the quality -> BlockCoder
// Decoder: the same steps in reverse; the padding is cut off at the end.
// Com SUB = 1 (4:2:0), o Cb e o Cr sao reduzidos antes dos blocos e aumentados no fim do descodificador.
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

    std::vector<DPlane> planos = forward_color(img);
    for (int k = 0; k < static_cast<int>(planos.size()); ++k) {
        // tamanho do plano k: com 4:2:0 o Cb e o Cr ficam com metade das linhas e das colunas
        int linhas = img.rows, colunas = img.cols;
        if (plano_420(img, k)) {
            planos[k] = reduz_420(planos[k], img.rows, img.cols);
            linhas = (img.rows + 1) / 2;
            colunas = (img.cols + 1) / 2;
        }
        const DPlane& p = planos[k];
        BlockCoder coder;
        for (int br = 0; br < linhas; br += 8)
            for (int bc = 0; bc < colunas; bc += 8) {
                double block[64], coef[64];
                for (int y = 0; y < 8; ++y)
                    for (int x = 0; x < 8; ++x) {  // outside the plane: repeat the border pixel
                        const int r = std::min(br + y, linhas - 1), c = std::min(bc + x, colunas - 1);
                        block[y * 8 + x] = p[static_cast<size_t>(r) * colunas + c];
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

    std::vector<DPlane> planes(static_cast<size_t>(img.channels));
    for (int k = 0; k < img.channels; ++k) {
        // o mesmo tamanho que o codificador usou para o plano k
        int linhas = img.rows, colunas = img.cols;
        if (plano_420(img, k)) {
            linhas = (img.rows + 1) / 2;
            colunas = (img.cols + 1) / 2;
        }
        DPlane& p = planes[k];
        p.assign(static_cast<size_t>(linhas) * colunas, 0.0);
        BlockCoder coder;
        for (int br = 0; br < linhas; br += 8)
            for (int bc = 0; bc < colunas; bc += 8) {
                BlockCoder::Block q;
                coder.decode(r, q);
                double coef[64], block[64];
                for (int i = 0; i < 64; ++i) coef[i] = dequantize(q[i], step);
                idct8x8(coef, block);
                for (int y = 0; y < 8 && br + y < linhas; ++y)  // keep only the pixels inside the plane
                    for (int x = 0; x < 8 && bc + x < colunas; ++x)
                        p[static_cast<size_t>(br + y) * colunas + bc + x] = block[y * 8 + x];
            }
        if (plano_420(img, k)) p = aumenta_420(p, img.rows, img.cols);  // volta ao tamanho da imagem
    }
    inverse_color(planes, img);
    return img;
}

}  // namespace ic

#endif  // IC_LOSSY_CODEC_H
