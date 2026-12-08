//
// Teste da dct8x8 com o exemplo dos slides de IC (slides 30-31, "The DCT 2D"):
// bloco X 8x8, tira-se 2^7 = 128 a cada pixel e aplica-se a DCT; o slide mostra os coeficientes arredondados
//
// compilar e correr (na pasta IC_proj2):
//   g++ -std=c++20 -Wall -Wextra -Isrc -o bin/test_dct_slides tests/parte3/correcao/test_dct_slides.cpp
//   ./bin/test_dct_slides
//

#include "lossy_core.h"

#include <cstdio>

int main(void)
{
  // slide 30: o bloco X
  double x[64] = { 183, 160,  94, 153, 194, 163, 132, 165,
                   183, 153, 116, 176, 187, 166, 130, 169,
                   179, 168, 171, 182, 179, 170, 131, 167,
                   177, 177, 179, 177, 179, 165, 131, 167,
                   178, 178, 179, 176, 182, 164, 130, 171,
                   179, 180, 180, 179, 183, 169, 132, 169,
                   179, 179, 180, 182, 183, 170, 129, 173,
                   180, 179, 181, 179, 181, 170, 130, 169 };
  // slide 31: os coeficientes Y arredondados
  int y[64] = { 313,  56, -27,  18,  78, -60,  27, -27,
                -38, -27,  13,  44,  32,  -1, -24, -10,
                -20, -17,  10,  33,  21,  -6, -16,  -9,
                -10,  -8,   9,  17,   9, -10, -13,   1,
                 -6,   1,   6,   4,  -3,  -7,  -5,   5,
                  2,   3,   0,  -3,  -7,  -4,   0,   3,
                  4,   4,  -1,  -2,  -9,   0,   2,   4,
                  3,   1,   0,  -4,  -2,  -1,   3,   1 };

  double centrado[64],coef[64];
  for(int i = 0;i < 64;i++)
    centrado[i] = x[i] - 128.0;
  ic::dct8x8(centrado,coef);

  int diferentes = 0;
  printf("a nossa DCT (arredondada); entre [ ] os valores diferentes do slide 31:\n");
  for(int lin = 0;lin < 8;lin++)
  {
    for(int col = 0;col < 8;col++)
    {
      int i = lin * 8 + col;
      int v = (int)std::lround(coef[i]);
      if(v != y[i])
      {
        diferentes++;
        printf(" [%4d]",v);
      }
      else
        printf("  %4d ",v);
    }
    printf("\n");
  }
  printf("\n%d de 64 coeficientes diferentes do slide  (%s)\n",diferentes,diferentes == 0 ? "OK" : "ERRO");
  return 0;
}
