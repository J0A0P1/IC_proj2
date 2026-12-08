//
// Exemplo completo de UM bloco 8x8 a passar por todo o codec com perdas, dos pixeis aos bits e de volta
// (usa as funcoes verdadeiras do codec: dct8x8, quality_to_step, quantize, kZigzag, AdaptiveK, BlockCoder, ...)
//
// compilar e correr (na pasta IC_proj2):
//   g++ -std=c++20 -Wall -Wextra -Isrc -o bin/exemplo_bloco tests/parte3/exemplo_bloco.cpp
//   ./bin/exemplo_bloco          (qualidade 50)
//   ./bin/exemplo_bloco 10       (outra qualidade: mais ou menos zeros)
//
// bloco: o exemplo classico do artigo do JPEG (Wallace), uma zona lisa de uma imagem real
//

#include "lossy_codec.h"
#include "metrics.h"

#include <cstdio>
#include <cstdlib>
#include <string>

// mostra 64 valores como uma grelha 8x8
static void grelha(const char* titulo,const double v[64],int casas)
{
  printf("%s\n",titulo);
  for(int lin = 0;lin < 8;lin++)
  {
    for(int col = 0;col < 8;col++)
      printf(" %8.*f",casas,v[lin * 8 + col]);
    printf("\n");
  }
  printf("\n");
}

// o codigo Golomb de n com parametro k, como texto de 0s e 1s (igual ao golomb_encode)
static std::string codigo(uint32_t n,int k)
{
  std::string s;
  uint32_t q = n >> k;
  if(q >= ic::kEscape)
  {
    s = std::string(ic::kEscape,'0') + " + 32 bits";
    return s;
  }
  s = std::string(q,'0') + "1";  // q em unario
  if(k > 0)
    s += " ";
  for(int i = k - 1;i >= 0;i--)  // resto em binario com k bits
    s += ((n >> i) & 1) ? '1' : '0';
  return s;
}

// escreve uma linha da tabela de codificacao e devolve o numero de bits usados
static int simbolo(const char* nome,int valor,uint32_t n,ic::AdaptiveK& ak)
{
  int k = ak.k();
  std::string c = codigo(n,k);
  int bits = 0;
  for(char ch : c)
    if(ch == '0' || ch == '1')
      bits++;
  printf("  %-10s valor %5d -> n = %4u   k = %d   codigo %-22s (%d bits)\n",nome,valor,n,k,c.c_str(),bits);
  ak.update(n);
  return bits;
}

int main(int argc,char** argv)
{
  int quality = 50;
  if(argc > 1)
    quality = atoi(argv[1]);

  double pix[64] = { 139, 144, 149, 153, 155, 155, 155, 155,
                     144, 151, 153, 156, 159, 156, 156, 156,
                     150, 155, 160, 163, 158, 156, 156, 156,
                     159, 161, 162, 160, 160, 159, 159, 159,
                     159, 160, 161, 162, 162, 155, 155, 155,
                     161, 161, 161, 161, 160, 157, 157, 157,
                     162, 162, 161, 163, 162, 157, 157, 157,
                     162, 162, 161, 161, 163, 158, 158, 158 };
  grelha("1) bloco original (pixeis 0..255)",pix,0);

  //
  // 2) centrar em 0 (o forward_color tira o meio = 128 em 8 bits)
  //
  double centrado[64];
  for(int i = 0;i < 64;i++)
    centrado[i] = pix[i] - 128.0;
  grelha("2) centrado (pixel - 128)",centrado,0);

  //
  // 3) DCT 8x8
  //
  double coef[64];
  ic::dct8x8(centrado,coef);
  grelha("3) coeficientes da DCT (canto de cima a esquerda = DC)",coef,1);

  //
  // 4) quantizacao com o passo da qualidade
  //
  double step = ic::quality_to_step(quality,8);
  ic::BlockCoder::Block q;
  double qd[64];
  for(int i = 0;i < 64;i++)
  {
    q[i] = ic::quantize(coef[i],step);
    qd[i] = (double)q[i];
  }
  printf("4) quantizacao: -q %d -> passo delta = %.3f   (q = round(coef / delta))\n",quality,step);
  grelha("",qd,0);

  //
  // 5) zigzag e last
  //
  printf("5) os 64 valores em zigzag (das frequencias baixas para as altas):\n  ");
  int last = 64;
  while(last > 0 && q[ic::kZigzag[last - 1]] == 0)
    last--;
  for(int i = 0;i < 64;i++)
    printf("%d ",q[ic::kZigzag[i]]);
  printf("\n  last = %d  -> so se escrevem as posicoes 0..%d; os %d zeros do fim nao custam bits\n\n",last,last - 1,64 - last);

  //
  // 6) codificacao: last, DC (diferenca para o bloco anterior; aqui e o 1.o bloco, o anterior conta como 0), ACs
  //
  printf("6) codificacao Golomb (to_unsigned: 0,-1,1,-2,2,... -> 0,1,2,3,4,...; k adaptativo; 4 bandas para os AC)\n");
  ic::AdaptiveK k_last,k_dc,k_ac[4];
  int total = 0;
  total += simbolo("last",last,(uint32_t)last,k_last);
  total += simbolo("DC (dif.)",q[0] - 0,ic::to_unsigned(q[0] - 0),k_dc);
  for(int i = 1;i < last;i++)
  {
    char nome[32];
    snprintf(nome,sizeof(nome),"AC %d (b%d)",i,ic::band(i));
    int v = q[ic::kZigzag[i]];
    total += simbolo(nome,v,ic::to_unsigned(v),k_ac[ic::band(i)]);
  }
  printf("  total: %d bits para 64 pixeis = %.3f bits por pixel (o original usa 8)\n",total,total / 64.0);

  // confirmacao com o BlockCoder verdadeiro
  ic::BitWriter w;
  ic::BlockCoder coder;
  coder.encode(w,q);
  w.finish();
  printf("  confirmacao com o BlockCoder do codec: %zu bytes = %zu bits (com os zeros de enchimento do ultimo byte)\n\n",
         w.bytes().size(),w.bytes().size() * 8);

  //
  // 7) descodificar: ler os bits, dequantizar, IDCT, voltar a por o 128, arredondar
  //
  ic::BitReader r(w.bytes());
  ic::BlockCoder decoder;
  ic::BlockCoder::Block q2;
  decoder.decode(r,q2);
  double deq[64],rec[64];
  for(int i = 0;i < 64;i++)
    deq[i] = ic::dequantize(q2[i],step);
  ic::idct8x8(deq,rec);
  double erro_max = 0.0;
  double mse = 0.0;
  for(int i = 0;i < 64;i++)
  {
    rec[i] = std::clamp(std::round(rec[i] + 128.0),0.0,255.0);
    double e = rec[i] - pix[i];
    erro_max = std::max(erro_max,std::abs(e));
    mse += e * e;
  }
  mse /= 64.0;
  grelha("7) bloco reconstruido pelo descodificador",rec,0);
  printf("  erro maximo = %.0f   MSE = %.3f   PSNR = %.2f dB\n",erro_max,mse,ic::psnr_from_mse(mse,255));
  return 0;
}
