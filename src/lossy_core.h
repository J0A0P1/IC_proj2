#ifndef IC_LOSSY_CORE_H
#define IC_LOSSY_CORE_H

//
// lossy_core.h -- Parte III (António): conversao de cor, DCT 8x8 e quantizacao do codec com perdas
//
// opcoes de compilacao (para as experiencias em tests/parte3/escolha; o valor por omissao e o escolhido):
//   COR  0 = RGB, 1 = YCbCr
//   QMAP 0 = -q linear, 1 = -q exponencial
//   SUB  0 = 4:4:4 (Cb e Cr inteiros), 1 = 4:2:0 (Cb e Cr com metade das linhas e das colunas)
//

#include "image_io.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace ic {

using DPlane = std::vector<double>;  // one channel, row-major, rows x cols

#ifndef COR
#define COR 1
#endif

//
// Imagem -> planos prontos para a DCT, com os valores centrados em 0
//
// cinzento (1 canal): plano = pixel - meio            (meio = 128 em 8 bits)
// cor (3 canais), COR = 1: RGB -> YCbCr (JPEG, slides 16-18)
//   Y  =  0.299    R + 0.587    G + 0.114    B   (brilho; depois tira-se o meio)
//   Cb = -0.168736 R - 0.331264 G + 0.5      B   (azul - brilho; ja fica a volta de 0)
//   Cr =  0.5      R - 0.418688 G - 0.081312 B   (vermelho - brilho; ja fica a volta de 0)
// cor, COR = 0: cada canal R, G, B tal como esta (so tira o meio)
//
inline std::vector<DPlane> forward_color(const Image& img)
{
  size_t n = (size_t)img.rows * (size_t)img.cols;   // numero de pixeis
  double meio = std::ldexp(1.0,img.bpp - 1);        // 2^(bpp-1)
  std::vector<DPlane> p((size_t)img.channels,DPlane(n));
  for(size_t i = 0;i < n;i++)
  {
    if(img.channels == 3 && COR == 1)
    {
      double r = img.px[3 * i + 0];
      double g = img.px[3 * i + 1];
      double b = img.px[3 * i + 2];
      p[0][i] =  0.299    * r + 0.587    * g + 0.114    * b - meio; // Y
      p[1][i] = -0.168736 * r - 0.331264 * g + 0.5      * b;        // Cb
      p[2][i] =  0.5      * r - 0.418688 * g - 0.081312 * b;        // Cr
    }
    else
    {
      for(int ch = 0;ch < img.channels;ch++)
        p[ch][i] = img.px[i * img.channels + ch] - meio;
    }
  }
  return p;
}

//
// Planos -> pixeis da imagem: o contrario do forward_color, arredondar e cortar para [0, maxval]
//   R = Y + 1.402    Cr
//   G = Y - 0.344136 Cb - 0.714136 Cr
//   B = Y + 1.772    Cb
//
inline void inverse_color(const std::vector<DPlane>& p,Image& img)
{
  size_t n = (size_t)img.rows * (size_t)img.cols;
  double meio = std::ldexp(1.0,img.bpp - 1);
  double maximo = (double)img.maxval;
  img.px.resize(img.samples());
  for(size_t i = 0;i < n;i++)
  {
    double v[3];
    if(img.channels == 3 && COR == 1)
    {
      double y = p[0][i] + meio;
      double cb = p[1][i];
      double cr = p[2][i];
      v[0] = y + 1.402    * cr;               // R
      v[1] = y - 0.344136 * cb - 0.714136 * cr; // G
      v[2] = y + 1.772    * cb;               // B
    }
    else
    {
      for(int ch = 0;ch < img.channels;ch++)
        v[ch] = p[ch][i] + meio;
    }
    for(int ch = 0;ch < img.channels;ch++)
      img.px[i * img.channels + ch] = (uint16_t)std::clamp(std::round(v[ch]),0.0,maximo);
  }
}

//
// Subamostragem 4:2:0: o Cb e o Cr ficam com metade das linhas e metade das colunas
// so faz sentido com YCbCr (COR = 1) e so nos planos de cor (k = 1 e 2); o Y fica inteiro
//
// com base nos resultados (exp_sub.sh + compara_rd.py, mesmo bpp) fica SUB = 0: o 4:2:0 so ganha nas taxas mais
// baixas da lena e do baboon (+0.4 dB) e perde no resto (ate -6.8 dB no airplane a 4 bpp), porque o detalhe da cor
// deitado fora nunca volta e a PSNR (medida em RGB) fica com um teto
//
#ifndef SUB
#define SUB 0
#endif

inline bool plano_420(const Image& img,int k)
{
  return SUB == 1 && COR == 1 && img.channels == 3 && k > 0;
}

//
// Plano rows x cols -> plano (rows+1)/2 x (cols+1)/2: cada valor e a media de um quadrado 2x2
// se rows ou cols for impar, o ultimo quadrado repete a ultima linha / coluna
//
inline DPlane reduz_420(const DPlane& p,int rows,int cols)
{
  int h = (rows + 1) / 2;
  int w = (cols + 1) / 2;
  DPlane m((size_t)h * (size_t)w);
  for(int lin = 0;lin < h;lin++)
  {
    for(int col = 0;col < w;col++)
    { // os 4 pixeis do quadrado: linhas l0 e l1, colunas c0 e c1
      size_t l0 = (size_t)(2 * lin);
      size_t l1 = (size_t)std::min(2 * lin + 1,rows - 1);
      size_t c0 = (size_t)(2 * col);
      size_t c1 = (size_t)std::min(2 * col + 1,cols - 1);
      double soma = p[l0 * cols + c0] + p[l0 * cols + c1] + p[l1 * cols + c0] + p[l1 * cols + c1];
      m[(size_t)lin * w + col] = soma / 4.0;
    }
  }
  return m;
}

//
// O contrario: plano pequeno -> plano rows x cols, cada valor pequeno e repetido nos 4 pixeis do seu quadrado 2x2
//
inline DPlane aumenta_420(const DPlane& m,int rows,int cols)
{
  int w = (cols + 1) / 2;
  DPlane p((size_t)rows * (size_t)cols);
  for(int lin = 0;lin < rows;lin++)
  {
    for(int col = 0;col < cols;col++)
      p[(size_t)lin * cols + col] = m[(size_t)(lin / 2) * w + col / 2];
  }
  return p;
}

//
// Tabela da DCT: C[k][n] = escala(k) * cos(pi * k * (2n+1) / 16)
//   escala(k) = sqrt(2/8), e no k = 0 ainda a dividir por sqrt(2) (correcao alfa(0) do padrao liso)
// sao sempre os mesmos 64 numeros, por isso calculam-se uma so vez (na primeira DCT)
// antes cada dct1d calculava 64 cossenos: na lena PPM eram ~12.6 milhoes de cossenos so no codificador
//
inline double C[8][8];
inline bool tabela_pronta = false;

inline void prepara_tabela()
{
  if(tabela_pronta == true)
    return;
  double pi = std::numbers::pi; // pi com a precisao maxima
  for(int k = 0;k < 8;k++)
  { // para cada padrao k
    double escala = std::sqrt(2.0 / 8.0);
    if(k == 0)
      escala = escala / std::sqrt(2.0);
    for(int n = 0;n < 8;n++)
      C[k][n] = escala * std::cos(pi * (double)k * (double)(2 * n + 1) / 16.0);
  }
  tabela_pronta = true;
}

//
// DCT 1D de 8 valores (notas de IC, eq. 1.81)
// X[k] = quanto os 8 pixeis se parecem com o padrao k (0 = liso, 7 = muda muito rapido)
//
inline void dct1d(const double x[8],double X[8])
{
  prepara_tabela();
  for(int k = 0;k < 8;k++)
  { // para cada padrao k
    double soma = 0.0;
    for(int n = 0;n < 8;n++) // percorre os 8 pixeis
      soma += C[k][n] * x[n];
    X[k] = soma;
  }
}

//
// DCT 1D inversa (notas de IC, eq. 1.82)
// volta a construir os 8 pixeis: cada pixel = soma dos 8 padroes, cada um pesado pelo seu coeficiente X[k]
// usa a mesma tabela: a dct1d soma ao longo de uma linha da tabela (k fixo), a idct1d ao longo de uma coluna
// (n fixo); a inversa da DCT e a transposta
//
inline void idct1d(const double X[8],double x[8])
{
  prepara_tabela();
  for(int n = 0;n < 8;n++)
  { // para cada pixel n
    double soma = 0.0;
    for(int k = 0;k < 8;k++) // junta a parte do padrao k
      soma += C[k][n] * X[k];
    x[n] = soma;
  }
}

//
// DCT 2D de um bloco 8x8 (in e out guardados linha a linha: posicao = linha * 8 + coluna)
// a DCT 2D e separavel: 1) DCT 1D em cada uma das 8 linhas, 2) DCT 1D em cada uma das 8 colunas
//
inline void dct8x8(const double in[64],double out[64])
{
  double tmp[64];   // resultado depois das linhas
  double a[8],b[8]; // 8 valores de entrada e de saida da DCT 1D
  for(int lin = 0;lin < 8;lin++)
  { // 1) cada linha
    for(int col = 0;col < 8;col++)
      a[col] = in[lin * 8 + col];
    dct1d(a,b);
    for(int col = 0;col < 8;col++)
      tmp[lin * 8 + col] = b[col];
  }
  for(int col = 0;col < 8;col++)
  { // 2) cada coluna
    for(int lin = 0;lin < 8;lin++)
      a[lin] = tmp[lin * 8 + col];
    dct1d(a,b);
    for(int lin = 0;lin < 8;lin++)
      out[lin * 8 + col] = b[lin];
  }
}

//
// DCT 2D inversa: o mesmo, mas com a idct1d
//
inline void idct8x8(const double in[64],double out[64])
{
  double tmp[64];
  double a[8],b[8];
  for(int lin = 0;lin < 8;lin++)
  { // 1) cada linha
    for(int col = 0;col < 8;col++)
      a[col] = in[lin * 8 + col];
    idct1d(a,b);
    for(int col = 0;col < 8;col++)
      tmp[lin * 8 + col] = b[col];
  }
  for(int col = 0;col < 8;col++)
  { // 2) cada coluna
    for(int lin = 0;lin < 8;lin++)
      a[lin] = tmp[lin * 8 + col];
    idct1d(a,b);
    for(int lin = 0;lin < 8;lin++)
      out[lin * 8 + col] = b[lin];
  }
}

//
// Passo de quantizacao (delta) a partir da qualidade -q (1..100): -q maior -> delta menor
// cada ~12 pontos de q (~6 em 16 bits) o delta passa a metade, o que da ~+6 dB de PSNR
// QMAP escolhe a formula (experiencia em tests/parte3/escolha/exp_qmap.sh):
//   0 = linear (a formula provisoria): delta = (101 - q) / 4  -> vai de 25 (q=1) a 0.25 (q=100)
//   1 = exponencial,  8 bits: delta = 2^(7 - 8 * (q - 1) / 99)    -> vai de 128 (q=1) a 0.5 (q=100)
//                    16 bits: delta = 2^(15 - 16 * (q - 1) / 99)  -> vai de 32768 (q=1) a 0.5 (q=100)
// em 16 bits tambem tem de chegar a 0.5: ha imagens que so usam uma parte pequena da escala de 0 a 65535
//
#ifndef QMAP
#define QMAP 1
#endif

inline double quality_to_step(int quality,int bpp)
{
  double bits = (double)bpp; // 8 ou 16
  double delta;
  if(QMAP == 0)
    delta = std::ldexp(1.0,bpp - 8) * (101.0 - (double)quality) / 4.0; // em 16 bits, 256 vezes maior
  else
    delta = std::pow(2.0,(bits - 1.0) - bits * (double)(quality - 1) / 99.0);
  return delta;
}

//
// Quantizacao: o coeficiente a dividir pelo passo, arredondado para o inteiro mais proximo
// e a unica perda do codec: o erro de cada coeficiente fica entre -step/2 e +step/2
//
inline int32_t quantize(double coef,double step)
{
  return (int32_t)std::lround(coef / step);
}

//
// O contrario: o inteiro vezes o passo
//
inline double dequantize(int32_t q,double step)
{
  return (double)q * step;
}

}  // namespace ic

#endif  // IC_LOSSY_CORE_H
