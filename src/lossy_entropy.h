#ifndef IC_LOSSY_ENTROPY_H
#define IC_LOSSY_ENTROPY_H

//
// lossy_entropy.h -- Parte III: codificacao de entropia de um bloco 8x8 de coeficientes quantizados
//
// depois da DCT e da quantizacao quase todos os coeficientes do bloco sao 0, e os outros estao perto do canto de
// cima a esquerda (frequencias baixas); por isso, para cada bloco escreve-se:
//   1. last = posicao (na ordem zigzag) a seguir ao ultimo coeficiente diferente de 0, de 0 a 64;
//      os zeros depois do last nao se escrevem (fazem o papel do EOB do JPEG, slide 41)
//   2. o DC (posicao 0, a media do bloco) menos o DC do bloco anterior: blocos vizinhos tem medias parecidas
//   3. os AC das posicoes 1 .. last-1, pela ordem zigzag, cada um com o k da sua banda de frequencia
// cada numero e escrito com o codigo de Golomb adaptativo do golomb.h
//
// opcoes de compilacao para a experiencia tests/parte3/escolha/exp_entropia.sh (1 = o escolhido, 0 = sem isso):
//   ZIGZAG 1 = ordem zigzag,             0 = ordem linha a linha
//   LAST   1 = escreve o last,           0 = escreve sempre os 64 coeficientes
//   DCDIF  1 = DC menos o DC anterior,   0 = DC tal como esta
//   BANDAS 1 = um k por cada uma das 4 bandas de AC, 0 = um so k para todos os AC
//
// com base nos resultados (exp_entropia.sh, 5 imagens, bytes com o mesmo -q; a imagem descodificada e igual em todas):
//   sem zigzag +11.1% (q=25) / +3.5% (q=50) / +2.1% (q=75)   -> o zigzag agrupa os zeros (slide 40)
//   sem last   +184% / +10.5% / -2.5%                        -> o last ganha muito nas taxas baixas
//   sem DC dif.  +5.6% / +1.5% / +0.7%                       -> DC previsto pelo bloco anterior (slide 35)
//   sem bandas   +1.7% / +5.3% / +5.4%                       -> cada banda tem valores de tamanho diferente
// fica tudo ligado; o last so perde nas taxas altas (poucos zeros no fim), e perde pouco
//

#include "bit_stream.h"
#include "golomb.h"

#include <array>
#include <cstdint>

namespace ic {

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

//
// kZigzag[i] = posicao na grelha 8x8 (linha * 8 + coluna) do i-esimo coeficiente lido em zigzag
//
inline constexpr int kZigzag[64] = {
   0, 1, 8,16, 9, 2, 3,10,
  17,24,32,25,18,11, 4, 5,
  12,19,26,33,40,48,41,34,
  27,20,13, 6, 7,14,21,28,
  35,42,49,56,57,50,43,36,
  29,22,15,23,30,37,44,51,
  58,59,52,45,38,31,39,46,
  53,60,61,54,47,55,62,63
};

//
// posicao na grelha do i-esimo coeficiente escrito: em zigzag ou, sem zigzag, linha a linha
//
inline int ordem(int i)
{
  if(ZIGZAG == 1)
    return kZigzag[i];
  return i;
}

//
// banda de frequencia da posicao i (em zigzag) de um AC: 1-5, 6-14, 15-27 e 28-63
// (sao as diagonais 1-2, 3-4, 5-6 e o resto da grelha)
//
inline int band(int i)
{
  if(BANDAS == 0)
    return 0;
  if(i <= 5)
    return 0;
  if(i <= 14)
    return 1;
  if(i <= 27)
    return 2;
  return 3;
}

//
// Codifica e descodifica os blocos de um plano
// ha um BlockCoder por plano: guarda o DC do bloco anterior e os 6 k adaptativos (last, DC e 4 bandas de AC)
//
class BlockCoder
{
public:
  using Block = std::array<int32_t,64>;  // os 64 coeficientes de um bloco, linha a linha

  void encode(BitWriter& w,const Block& q)
  {
    // 1) last: do fim para o inicio, salta os zeros
    int last = 64;
    if(LAST == 1)
    {
      while(last > 0 && q[ordem(last - 1)] == 0)
        last--;
      escreve(w,k_last,(uint32_t)last);
    }
    // 2) DC: so a diferenca para a previsao (o DC do bloco anterior)
    int32_t previsao = 0;
    if(DCDIF == 1)
      previsao = dc_anterior;
    escreve(w,k_dc,to_unsigned(q[0] - previsao));
    dc_anterior = q[0];
    // 3) AC: posicoes 1 .. last-1, cada um com o k da sua banda
    for(int i = 1;i < last;i++)
      escreve(w,k_ac[band(i)],to_unsigned(q[ordem(i)]));
  }

  void decode(BitReader& r,Block& q)
  {
    q.fill(0); // tudo o que vem depois do last fica 0
    // 1) last
    uint32_t last = 64;
    if(LAST == 1)
      last = le(r,k_last);
    if(last > 64)
      throw CodecError("corrupt compressed file"); // so num ficheiro estragado
    // 2) DC = previsao + diferenca
    int32_t previsao = 0;
    if(DCDIF == 1)
      previsao = dc_anterior;
    q[0] = previsao + to_signed(le(r,k_dc));
    dc_anterior = q[0];
    // 3) AC: cada valor volta para a sua posicao na grelha
    for(int i = 1;i < (int)last;i++)
      q[ordem(i)] = to_signed(le(r,k_ac[band(i)]));
  }

private:
  //
  // escreve n com o k atual e so DEPOIS junta n a media: assim o descodificador, que ainda nao conhece n,
  // consegue calcular o mesmo k
  //
  static void escreve(BitWriter& w,AdaptiveK& ak,uint32_t n)
  {
    golomb_encode(w,n,ak.k());
    ak.update(n);
  }

  static uint32_t le(BitReader& r,AdaptiveK& ak)
  {
    uint32_t n = golomb_decode(r,ak.k());
    ak.update(n);
    return n;
  }

  int32_t dc_anterior = 0;  // DC do bloco anterior (comeca a 0 em cada plano)
  AdaptiveK k_last;         // k do last
  AdaptiveK k_dc;           // k das diferencas do DC
  AdaptiveK k_ac[4];        // k de cada banda de AC
};

}  // namespace ic

#endif  // IC_LOSSY_ENTROPY_H
