//
// Teste da DCT 2D (dct8x8 e idct8x8 em src/lossy_core.h)
//
// compilar e correr (no terminal Linux/WSL, na pasta IC_proj2):
//   g++ -std=c++20 -Wall -Wextra -Isrc -o bin/test_dct8x8 tests/parte3/correcao/test_dct8x8.cpp
//   ./bin/test_dct8x8
//
// teste 1: bloco liso (tudo 100)       -> so o coeficiente DC (canto superior esquerdo) e diferente de 0
// teste 2: bloco com riscas verticais  -> so a primeira linha de coeficientes e diferente de 0
// teste 3: ida e volta (DCT e depois IDCT) num bloco qualquer -> tem de voltar o bloco original
//

#include "lossy_core.h"
#include <cmath>
#include <cstdio>

static void mostra(const char *titulo,const double b[64])
{
  std::printf("%s\n",titulo);
  for(int lin = 0;lin < 8;lin++)
  {
    for(int col = 0;col < 8;col++)
      std::printf(" %8.2f",std::fabs(b[lin * 8 + col]) < 0.005 ? 0.0 : b[lin * 8 + col]);
    std::printf("\n");
  }
  std::printf("\n");
}

int main(void)
{
  double bloco[64],coef[64],volta[64];

  // teste 1: bloco liso
  for(int i = 0;i < 64;i++)
    bloco[i] = 100.0;
  ic::dct8x8(bloco,coef);
  mostra("teste 1: bloco liso (tudo 100) -> coeficientes",coef);

  // teste 2: metade esquerda escura, metade direita clara (igual em todas as linhas)
  for(int lin = 0;lin < 8;lin++)
    for(int col = 0;col < 8;col++)
      bloco[lin * 8 + col] = (col < 4) ? 0.0 : 255.0;
  ic::dct8x8(bloco,coef);
  mostra("teste 2: esquerda escura, direita clara -> coeficientes",coef);

  // teste 3: ida e volta num bloco "qualquer"
  for(int i = 0;i < 64;i++)
    bloco[i] = (double)((i * 37 + 11) % 256);
  ic::dct8x8(bloco,coef);
  ic::idct8x8(coef,volta);
  double erro_max = 0.0;
  for(int i = 0;i < 64;i++)
    erro_max = std::fmax(erro_max,std::fabs(volta[i] - bloco[i]));
  std::printf("teste 3: ida e volta -> erro maximo = %.2e  %s\n",erro_max,erro_max < 1e-9 ? "(OK)" : "(ERRADO!)");
  return 0;
}
