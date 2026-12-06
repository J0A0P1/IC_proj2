//
// Teste da conversao de cor (forward_color e inverse_color em src/lossy_core.h)
//
// compilar e correr (no terminal Linux/WSL, na pasta IC_proj2):
//   g++ -std=c++20 -Wall -Wextra -Isrc -o bin/test_cor tests/parte3/correcao/test_cor.cpp
//   ./bin/test_cor
//
// teste 1: algumas cores conhecidas -> valores de Y, Cb, Cr (cinzento: Cb = Cr = 0)
// teste 2: ida e volta (RGB -> YCbCr -> RGB) com todas as cores possiveis em passos de 5
//          -> tem de voltar exatamente o mesmo pixel (sem DCT nem quantizacao nao ha perdas)
//

#include "lossy_core.h"
#include <cstdio>
#include <cstdlib>

int main(void)
{
  // teste 1: cores conhecidas
  int cores[6][3] = { {0,0,0},{255,255,255},{128,128,128},{255,0,0},{0,255,0},{0,0,255} };
  const char *nomes[6] = { "preto","branco","cinzento","vermelho","verde","azul" };
  ic::Image img;
  img.rows = 1;
  img.cols = 6;
  img.channels = 3;
  img.px.resize(img.samples());
  for(int i = 0;i < 6;i++)
    for(int ch = 0;ch < 3;ch++)
      img.px[3 * i + ch] = (uint16_t)cores[i][ch];
  std::vector<ic::DPlane> p = ic::forward_color(img);
  std::printf("teste 1 (Y ja com o meio tirado, ou seja Y - 128):\n");
  for(int i = 0;i < 6;i++)
    std::printf("  %-9s RGB=(%3d,%3d,%3d) -> Y=%8.2f Cb=%8.2f Cr=%8.2f\n",nomes[i],cores[i][0],cores[i][1],cores[i][2],p[0][i],p[1][i],p[2][i]);

  // teste 2: ida e volta com muitas cores
  ic::Image todas;
  todas.channels = 3;
  todas.rows = 1;
  todas.cols = 52 * 52 * 52;
  todas.px.resize(todas.samples());
  int i = 0;
  for(int r = 0;r <= 255;r += 5)
    for(int g = 0;g <= 255;g += 5)
      for(int b = 0;b <= 255;b += 5)
      {
        todas.px[3 * i + 0] = (uint16_t)r;
        todas.px[3 * i + 1] = (uint16_t)g;
        todas.px[3 * i + 2] = (uint16_t)b;
        i++;
      }
  ic::Image volta = todas;
  ic::inverse_color(ic::forward_color(todas),volta);
  int diferentes = 0,erro_max = 0;
  for(size_t k = 0;k < todas.samples();k++)
  {
    int e = std::abs((int)volta.px[k] - (int)todas.px[k]);
    if(e != 0)
      diferentes++;
    if(e > erro_max)
      erro_max = e;
  }
  std::printf("\nteste 2: ida e volta com %d cores -> %d valores diferentes, erro maximo = %d  %s\n",
              i,diferentes,erro_max,diferentes == 0 ? "(OK)" : "(ERRADO!)");
  return 0;
}
