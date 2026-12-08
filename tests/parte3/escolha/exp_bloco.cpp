//
// Experiencia: tamanho do bloco da DCT (4x4, 8x8, 16x16, 32x32)
//
// O codec so tem blocos 8x8 (o BlockCoder trabalha com 64 coeficientes), por isso aqui faz-se a mesma cadeia
// para cada tamanho N, mas com um codificador IDEAL em vez do Golomb:
//   1) plano Y da imagem (forward_color, ja centrado em 0), blocos NxN com enchimento repetindo a borda (slide 34)
//   2) DCT NxN separavel (eq. 1.81 das notas com N em vez de 8), quantizacao com o mesmo delta para todos os N
//   3) bits = entropia de 1.a ordem dos simbolos (o minimo que um codificador ideal gastaria):
//        DC: diferenca para o DC do bloco anterior (slide 35)
//        AC: agrupados em 15 bandas pela frequencia normalizada (u + v) * 8 / N, uma entropia por banda
//      -> o mesmo modelo para todos os N, para a comparacao ser justa
//   4) PSNR do plano Y reconstruido (IDCT) contra o original
// Depois compara a PSNR com o MESMO bpp (interpolacao, como o compara_rd.py) e mede o tempo da DCT + IDCT.
//
// compilar e correr (na pasta IC_proj2):
//   g++ -std=c++20 -O2 -Wall -Wextra -Isrc -o bin/exp_bloco tests/parte3/escolha/exp_bloco.cpp
//   ./bin/exp_bloco ../../../../ic-trab2-docs/imgs-ppm/lena.ppm ...
//

#include "lossy_core.h"

#include <chrono>
#include <cstdio>
#include <map>
#include <vector>

// tabela de cossenos da DCT de tamanho n: C[k * n + i] = sqrt(2/n) alfa(k) cos(pi k (2i+1) / 2n)
static std::vector<double> tabela(int n)
{
  std::vector<double> c((size_t)(n * n));
  for(int k = 0;k < n;k++)
  {
    double escala = std::sqrt(2.0 / n);
    if(k == 0)
      escala = escala / std::sqrt(2.0);
    for(int i = 0;i < n;i++)
      c[(size_t)(k * n + i)] = escala * std::cos(std::numbers::pi * k * (2 * i + 1) / (2.0 * n));
  }
  return c;
}

// DCT 2D (inversa = 0) ou IDCT 2D (inversa = 1) de um bloco n x n, separavel: linhas e depois colunas
static void dct2d(const double* in,double* out,int n,const std::vector<double>& c,int inversa)
{
  std::vector<double> tmp((size_t)(n * n));
  for(int lin = 0;lin < n;lin++)
  { // linhas
    for(int k = 0;k < n;k++)
    {
      double soma = 0.0;
      for(int i = 0;i < n;i++)
        soma += (inversa ? c[(size_t)(i * n + k)] : c[(size_t)(k * n + i)]) * in[lin * n + i];
      tmp[(size_t)(lin * n + k)] = soma;
    }
  }
  for(int col = 0;col < n;col++)
  { // colunas
    for(int k = 0;k < n;k++)
    {
      double soma = 0.0;
      for(int i = 0;i < n;i++)
        soma += (inversa ? c[(size_t)(i * n + k)] : c[(size_t)(k * n + i)]) * tmp[(size_t)(i * n + col)];
      out[k * n + col] = soma;
    }
  }
}

// entropia (bits no total) de uma contagem de simbolos
static double bits_entropia(const std::map<int,long>& cont)
{
  long total = 0;
  for(auto& e : cont)
    total += e.second;
  double bits = 0.0;
  for(auto& e : cont)
    bits -= (double)e.second * std::log2((double)e.second / (double)total);
  return bits;
}

struct Ponto { double bpp, psnr; };

// a cadeia toda para um tamanho de bloco n e um passo delta; devolve (bpp, PSNR) e soma o tempo da DCT
static Ponto corre(const ic::DPlane& y,int rows,int cols,int n,double delta,double& tempo)
{
  std::vector<double> c = tabela(n);
  std::map<int,long> dc;          // diferencas do DC
  std::map<int,long> ac[15];      // AC por banda
  ic::DPlane rec((size_t)rows * (size_t)cols);
  std::vector<double> bloco((size_t)(n * n)),coef((size_t)(n * n)),volta((size_t)(n * n));
  int dc_ant = 0;
  for(int br = 0;br < rows;br += n)
  {
    for(int bc = 0;bc < cols;bc += n)
    {
      for(int lin = 0;lin < n;lin++)
        for(int col = 0;col < n;col++)
          bloco[(size_t)(lin * n + col)] = y[(size_t)std::min(br + lin,rows - 1) * cols + std::min(bc + col,cols - 1)];
      auto t0 = std::chrono::steady_clock::now();
      dct2d(bloco.data(),coef.data(),n,c,0);
      tempo += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
      for(int i = 0;i < n * n;i++)
      {
        int q = ic::quantize(coef[(size_t)i],delta);
        int u = i / n;
        int v = i % n;
        if(i == 0)
        {
          dc[q - dc_ant]++;
          dc_ant = q;
        }
        else
          ac[std::min(14,(u + v) * 8 / n)][q]++;
        coef[(size_t)i] = ic::dequantize(q,delta);
      }
      t0 = std::chrono::steady_clock::now();
      dct2d(coef.data(),volta.data(),n,c,1);
      tempo += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
      for(int lin = 0;lin < n && br + lin < rows;lin++)
        for(int col = 0;col < n && bc + col < cols;col++)
          rec[(size_t)(br + lin) * cols + bc + col] = volta[(size_t)(lin * n + col)];
    }
  }
  double bits = bits_entropia(dc);
  for(int b = 0;b < 15;b++)
    bits += bits_entropia(ac[b]);
  double mse = 0.0;
  for(size_t i = 0;i < y.size();i++)
  { // compara em pixeis inteiros 0..255, como o img_cmp
    double a = std::clamp(std::round(y[i] + 128.0),0.0,255.0);
    double b = std::clamp(std::round(rec[i] + 128.0),0.0,255.0);
    mse += (a - b) * (a - b);
  }
  mse /= (double)y.size();
  Ponto p;
  p.bpp = bits / ((double)rows * cols);
  p.psnr = 10.0 * std::log10(255.0 * 255.0 / mse);
  return p;
}

// PSNR com um certo bpp, por interpolacao linear entre os pontos vizinhos (-1 se fora da curva)
static double psnr_em(const std::vector<Ponto>& c,double bpp)
{
  for(size_t i = 0;i + 1 < c.size();i++)
  {
    double b0 = c[i].bpp,b1 = c[i + 1].bpp;
    if((b0 <= bpp && bpp <= b1) || (b1 <= bpp && bpp <= b0))
      return c[i].psnr + (c[i + 1].psnr - c[i].psnr) * (bpp - b0) / (b1 - b0);
  }
  return -1.0;
}

int main(int argc,char** argv)
{
  //
  // verificacao: a DCT generica com n = 8 tem de dar o mesmo que a dct8x8 do codec
  //
  double teste[64],a[64],b[64];
  for(int i = 0;i < 64;i++)
    teste[i] = (double)((i * 37) % 255) - 128.0;
  ic::dct8x8(teste,a);
  dct2d(teste,b,8,tabela(8),0);
  double dif = 0.0;
  for(int i = 0;i < 64;i++)
    dif = std::max(dif,std::abs(a[i] - b[i]));
  printf("verificacao: DCT generica n=8 vs dct8x8 -> diferenca maxima %.2g (%s)\n\n",dif,dif < 1e-9 ? "OK" : "ERRO");

  int tamanhos[4] = { 4,8,16,32 };
  double alvos[4] = { 0.25,0.5,1.0,2.0 };
  for(int f = 1;f < argc;f++)
  {
    ic::Image img = ic::read_image(argv[f],ic::RawParams{});
    ic::DPlane y = ic::forward_color(img)[0];   // Y (ou o cinzento), ja centrado em 0
    printf("%s (%dx%d, plano Y)\n",argv[f],img.rows,img.cols);
    printf("  bloco   PSNR a 0.25 bpp   0.5 bpp     1 bpp     2 bpp   tempo DCT+IDCT\n");
    for(int t = 0;t < 4;t++)
    {
      int n = tamanhos[t];
      std::vector<Ponto> curva;
      double tempo = 0.0;
      for(int q = 5;q <= 95;q += 5)
        curva.push_back(corre(y,img.rows,img.cols,n,ic::quality_to_step(q,8),tempo));
      printf("  %2dx%-2d ",n,n);
      for(int j = 0;j < 4;j++)
      {
        double p = psnr_em(curva,alvos[j]);
        if(p < 0)
          printf("%*s",j == 0 ? 14 : 10,"-");   // bpp fora da curva desta imagem
        else
          printf("%*.2f",j == 0 ? 14 : 10,p);
      }
      printf("   %8.0f ms\n",1000.0 * tempo / 19.0);
    }
    printf("\n");
  }
  return 0;
}
