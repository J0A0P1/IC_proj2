#ifndef IC_LOSSY_CODEC_H
#define IC_LOSSY_CODEC_H

//
// lossy_codec.h -- Parte III, item 6: o codec com perdas, a cola entre a transformada e a quantizacao
// (lossy_core.h) e a codificacao de entropia (lossy_entropy.h)
//
// codificador, para cada plano (Y, Cb, Cr ou cinzento):
//   [4:2:0 nos planos de cor, so com SUB = 1] -> blocos 8x8 (o ultimo bloco de cada linha / coluna e completado
//   repetindo o pixel da borda) -> DCT -> quantizacao com o passo da qualidade -> BlockCoder
// descodificador: os mesmos passos ao contrario; no fim corta o que estava fora do plano
//
// ficheiro comprimido: cabecalho da imagem (image_header.h, assinatura "ICY2"), qualidade em 8 bits, e depois os
// blocos do plano 0 (linha a linha), do plano 1 e do plano 2
//

#include "bit_stream.h"
#include "image_header.h"
#include "image_io.h"
#include "lossy_core.h"
#include "lossy_entropy.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace ic {

inline constexpr char kLossyMagic[4] = {'I','C','Y','2'};

//
// Imagem -> bytes do ficheiro comprimido
//
inline std::vector<uint8_t> lossy_encode(const Image& img,int quality)
{
  BitWriter w;
  write_image_header(w,kLossyMagic,img);
  w.write_bits((uint32_t)quality,8);
  double step = quality_to_step(quality,img.bpp);

  std::vector<DPlane> planos = forward_color(img);
  for(int k = 0;k < (int)planos.size();k++)
  {
    // tamanho do plano k: com 4:2:0 o Cb e o Cr ficam com metade das linhas e das colunas
    int linhas = img.rows;
    int colunas = img.cols;
    if(plano_420(img,k))
    {
      planos[k] = reduz_420(planos[k],img.rows,img.cols);
      linhas = (img.rows + 1) / 2;
      colunas = (img.cols + 1) / 2;
    }
    const DPlane& p = planos[k];
    BlockCoder coder; // um por plano: cada plano tem o seu DC anterior e os seus k
    for(int br = 0;br < linhas;br += 8)
    {
      for(int bc = 0;bc < colunas;bc += 8)
      { // bloco com o canto de cima a esquerda em (br, bc)
        double bloco[64];
        for(int y = 0;y < 8;y++)
        {
          for(int x = 0;x < 8;x++)
          { // fora do plano repete o pixel da borda
            int r = std::min(br + y,linhas - 1);
            int c = std::min(bc + x,colunas - 1);
            bloco[y * 8 + x] = p[(size_t)r * colunas + c];
          }
        }
        double coef[64];
        dct8x8(bloco,coef);
        BlockCoder::Block q;
        for(int i = 0;i < 64;i++)
          q[i] = quantize(coef[i],step);
        coder.encode(w,q);
      }
    }
  }
  w.finish(); // completa o ultimo byte com zeros
  return w.bytes();
}

//
// Bytes do ficheiro comprimido -> imagem (com o formato, o tamanho e o cabecalho do original)
//
inline Image lossy_decode(const std::vector<uint8_t>& data)
{
  BitReader r(data);
  Image img = read_image_header(r,kLossyMagic);
  int quality = (int)r.read_bits(8);
  if(quality < 1 || quality > 100)
    throw CodecError("corrupt file header");
  double step = quality_to_step(quality,img.bpp); // o mesmo passo que o codificador usou

  std::vector<DPlane> planos((size_t)img.channels);
  for(int k = 0;k < img.channels;k++)
  {
    // o mesmo tamanho que o codificador usou para o plano k
    int linhas = img.rows;
    int colunas = img.cols;
    if(plano_420(img,k))
    {
      linhas = (img.rows + 1) / 2;
      colunas = (img.cols + 1) / 2;
    }
    DPlane& p = planos[k];
    p.assign((size_t)linhas * colunas,0.0);
    BlockCoder coder;
    for(int br = 0;br < linhas;br += 8)
    {
      for(int bc = 0;bc < colunas;bc += 8)
      {
        BlockCoder::Block q;
        coder.decode(r,q);
        double coef[64];
        for(int i = 0;i < 64;i++)
          coef[i] = dequantize(q[i],step);
        double bloco[64];
        idct8x8(coef,bloco);
        for(int y = 0;y < 8 && br + y < linhas;y++)
        { // guarda so os pixeis dentro do plano
          for(int x = 0;x < 8 && bc + x < colunas;x++)
            p[(size_t)(br + y) * colunas + bc + x] = bloco[y * 8 + x];
        }
      }
    }
    if(plano_420(img,k))
      p = aumenta_420(p,img.rows,img.cols); // volta ao tamanho da imagem
  }
  inverse_color(planos,img);
  return img;
}

}  // namespace ic

#endif  // IC_LOSSY_CODEC_H
