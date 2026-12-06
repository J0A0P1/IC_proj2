//
// Teste da DCT 1D (dct1d em src/lossy_core.h)
//
// compilar e correr (no terminal Linux/WSL, na pasta IC_proj2):
//   g++ -std=c++20 -Wall -Wextra -Isrc -o bin/test_dct tests/parte3/correcao/test_dct.cpp
//   ./bin/test_dct                          (linha lisa: 8 x 100)
//   ./bin/test_dct 0 0 0 0 255 255 255 255  (os teus 8 pixeis)
//

#include "lossy_core.h"
#include <cstdio>
#include <cstdlib>

int main(int argc,char **argv)
{
  double x[8] = { 100,100,100,100,100,100,100,100 };
  if(argc == 9)
    for(int i = 0;i < 8;i++)
      x[i] = std::atof(argv[i + 1]);
  double X[8];
  ic::dct1d(x,X);
  std::printf("pixeis:");
  for(int i = 0;i < 8;i++)
    std::printf(" %g",x[i]);
  std::printf("\n");
  for(int k = 0;k < 8;k++)
    std::printf("X[%d] = %9.3f\n",k,X[k]);
  return 0;
}
