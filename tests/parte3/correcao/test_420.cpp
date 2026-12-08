//
// Teste do 4:2:0 (reduz_420 / aumenta_420 em src/lossy_core.h)
//
// compilar e correr (na pasta IC_proj2):
//   g++ -std=c++20 -Wall -Wextra -Isrc -o bin/test_420 tests/parte3/correcao/test_420.cpp
//   ./bin/test_420
//

#include "lossy_core.h"

#include <cstdio>

// mostra um plano rows x cols
static void mostra(const char* nome,const ic::DPlane& p,int rows,int cols)
{
  printf("%s (%dx%d):\n",nome,rows,cols);
  for(int lin = 0;lin < rows;lin++)
  {
    for(int col = 0;col < cols;col++)
      printf(" %6.2f",p[(size_t)lin * cols + col]);
    printf("\n");
  }
}

int main(void)
{
  //
  // teste 1: plano 4x4 -> 2x2 (cada valor e a media de um quadrado 2x2)
  //
  ic::DPlane a = {  0,  2, 10, 10,
                    4,  6, 10, 10,
                    1,  1, 50, 70,
                    1,  1, 30, 10 };
  ic::DPlane m = ic::reduz_420(a,4,4);
  mostra("teste 1: original",a,4,4);
  mostra("teste 1: reduzido",m,2,2);
  ic::DPlane b = ic::aumenta_420(m,4,4);
  mostra("teste 1: aumentado de novo",b,4,4);
  printf("\n");

  //
  // teste 2: plano 3x3 (impar) -> 2x2
  //
  ic::DPlane c = { 1, 2, 3,
                   4, 5, 6,
                   7, 8, 9 };
  ic::DPlane mc = ic::reduz_420(c,3,3);
  mostra("teste 2: original",c,3,3);
  mostra("teste 2: reduzido",mc,2,2);
  printf("\n");

  //
  // teste 3: o teste 1 com cada quadrado 2x2 liso -> reduzir e aumentar tem de dar o original sem erro
  //
  ic::DPlane d = {  3,  3, 10, 10,
                    3,  3, 10, 10,
                    1,  1, 40, 40,
                    1,  1, 40, 40 };
  ic::DPlane e = ic::aumenta_420(ic::reduz_420(d,4,4),4,4);
  double erro = 0.0;
  for(size_t i = 0;i < d.size();i++)
    erro = std::max(erro,std::abs(e[i] - d[i]));
  printf("teste 3: quadrados lisos, reduzir e aumentar -> erro maximo = %g  (%s)\n",erro,erro == 0.0 ? "OK" : "ERRO");
  return 0;
}
