#ifndef IC_LOSSY_ENTROPY_H
#define IC_LOSSY_ENTROPY_H

// Entropy coding of the quantized DCT coefficients of one 8x8 block (lossy codec).
//
// After the DCT and the quantization most coefficients of a block are 0, and the
// non-zero ones are near the top-left corner (low frequencies). So, for each block:
//   1. read the 64 coefficients in zigzag order (low to high frequency, as in JPEG);
//   2. last = position after the last non-zero coefficient (0..64): code it, and
//      nothing after it (all those zeros cost no bits);
//   3. DC (position 0, the mean of the block): code the difference to the DC of the
//      previous block, because neighbour blocks have similar means;
//   4. AC (positions 1..last-1): code each value.
// Every number is coded with the adaptive Golomb code of golomb.h. AC values use
// a different k for each frequency band, because high frequencies are smaller.

#include "bit_stream.h"
#include "golomb.h"

#include <array>
#include <cstdint>

namespace ic {

// kZigzag[i] = raster position (row * 8 + col) of the i-th coefficient in zigzag order
inline constexpr std::array<int, 64> kZigzag = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48,
    41, 34, 27, 20, 13, 6,  7,  14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23,
    30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

//
// Opcoes de compilacao para a experiencia tests/parte3/escolha/exp_entropia.sh (1 = o escolhido, 0 = sem isso):
//   ZIGZAG 1 = ordem zigzag,             0 = ordem linha a linha
//   LAST   1 = escreve o last,           0 = escreve sempre os 64 coeficientes
//   DCDIF  1 = DC menos o DC anterior,   0 = DC tal como esta
//   BANDAS 1 = um k por cada uma das 4 bandas de AC, 0 = um so k para todos os AC
//
// com base nos resultados (exp_entropia.sh, 5 imagens, bytes com o mesmo -q; a imagem descodificada e igual em todas):
//   sem zigzag +11.1% (q=25) / +3.5% (q=50) / +2.1% (q=75)   -> o zigzag agrupa os zeros (slide 40)
//   sem last   +184% / +10.5% / -2.5%                        -> o last (o EOB do JPEG, slide 41) ganha muito nas taxas baixas
//   sem DC dif.  +5.6% / +1.5% / +0.7%                       -> DC previsto pelo bloco anterior (slide 35)
//   sem bandas   +1.7% / +5.3% / +5.4%                       -> cada banda tem valores de tamanho diferente
// fica tudo ligado; o last so perde nas taxas altas (poucos zeros no fim), e perde pouco
//
#ifndef ZIGZAG
#define ZIGZAG 1
#endif
#ifndef LAST
#define LAST 1
#endif
#ifndef DCDIF
#define DCDIF 1
#endif
#ifndef BANDAS
#define BANDAS 1
#endif

// posicao na grelha (linha * 8 + coluna) do i-esimo coeficiente escrito
inline int ordem(int i) { return ZIGZAG == 1 ? kZigzag[i] : i; }

/// Band of a zigzag position: 1-5, 6-14, 15-27, 28-63 (position 0 is the DC).
inline int band(int i)
{
  if(BANDAS == 0)
    return 0;
  return i <= 5 ? 0 : i <= 14 ? 1 : i <= 27 ? 2 : 3;
}

/// One per plane: the DC of the previous block and the adaptive k's.
class BlockCoder {
public:
    using Block = std::array<int32_t, 64>;  // raster order inside the block

    void encode(BitWriter& w, const Block& q) {
        int last = 64;
        if (LAST == 1) {
            while (last > 0 && q[ordem(last - 1)] == 0) --last;
            code(w, k_last_, static_cast<uint32_t>(last));
        }

        const int32_t dc = q[0];
        const int32_t pred = DCDIF == 1 ? prev_dc_ : 0;  // previsao do DC
        code(w, k_dc_, to_unsigned(dc - pred));
        prev_dc_ = dc;

        for (int i = 1; i < last; ++i) code(w, k_ac_[band(i)], to_unsigned(q[ordem(i)]));
    }

    void decode(BitReader& r, Block& q) {
        q.fill(0);
        uint32_t last = 64;
        if (LAST == 1) last = decode(r, k_last_);
        if (last > 64) throw CodecError("corrupt compressed file");

        const int32_t pred = DCDIF == 1 ? prev_dc_ : 0;
        prev_dc_ = pred + to_signed(decode(r, k_dc_));
        q[0] = prev_dc_;

        for (int i = 1; i < static_cast<int>(last); ++i) q[ordem(i)] = to_signed(decode(r, k_ac_[band(i)]));
    }

private:
    static void code(BitWriter& w, AdaptiveK& ak, uint32_t n) {
        golomb_encode(w, n, ak.k());
        ak.update(n);
    }
    static uint32_t decode(BitReader& r, AdaptiveK& ak) {
        const uint32_t n = golomb_decode(r, ak.k());
        ak.update(n);
        return n;
    }

    int32_t prev_dc_ = 0;
    AdaptiveK k_last_, k_dc_;
    std::array<AdaptiveK, 4> k_ac_{};
};

}  // namespace ic

#endif  // IC_LOSSY_ENTROPY_H
