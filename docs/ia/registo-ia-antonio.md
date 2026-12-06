# Registo de uso de IA — António (Trabalho 2, Parte III)

Formato do grupo: problema → o que a IA propôs → como verifiquei → estava certo? → o que mudei → o que aprendi.

## Claude Code (Claude Opus 5.5) — estudo da teoria

- **Problema:** estudar a matéria da Parte III (codec com perdas) antes de programar.
- **O que a IA fez:** esclareceu dúvidas enquanto estudei os slides (YCbCr, subamostragem, DCT, quantização, JPEG) e
  as notas (secção 1.4.2, DCT-II).
- **Como verifiquei:** comparei as explicações com os slides e as notas.
- **Estava certo?** Sim.
- **O que aprendi:**
  - a DCT não perde informação, só concentra a energia em poucos coeficientes;
  - a perda está toda na quantização (arredondar é irreversível);
  - o olho é mais sensível ao brilho do que à cor, e por isso a cor pode ser subamostrada (4:2:0 = metade dos dados).

## Claude Code (Claude Opus 5.5) — pesquisa de melhorias

- **Problema:** que melhorias fazer ao codec, justificadas com literatura?
- **O que a IA propôs:** pesquisa na web e uma lista de melhorias simples, cada uma com a sua experiência:
  - E1: cor com e sem 4:2:0;
  - E2: matriz de quantização uniforme, JPEG ou "suave";
  - E3: passo maior para Cb/Cr;
  - E4: zona morta no `quantize`;
  - E5: reconstrução puxada para zero no `dequantize`.

  Rejeitadas por serem complexas demais: trellis, RD-OPT completo, modelo visual de Watson, DCT rápida de Loeffler.
- **Referências confirmadas:**
  - Wallace, *The JPEG Still Picture Compression Standard*;
  - Watson, SPIE vol. 1913 (1993), matrizes percetuais;
  - Ratnakar & Livny, *RD-OPT*;
  - Duda, arXiv 2007.12055 (quantização quase uniforme).
- **Estava certo?** **Não à primeira.** A IA atribuiu ao arXiv 2007.12055 um ganho de "+1,5 dB com tabelas de
  Laplace" que vinha de outro resultado da pesquisa. Detetei-o ao pedir os artigos reais; a IA corrigiu. Esse número
  não vai ser usado.
- **O que mudei:** só cito no relatório o que eu próprio ler. As previsões da IA (ex.: "o uniforme ganha na PSNR")
  são hipóteses a verificar nas experiências, não factos.
- **O que aprendi:** confirmar sempre a fonte de cada afirmação da IA antes de a usar.

## Claude Code (Claude Opus 5.5) — DCT 1D (`dct1d` em `src/lossy_core.h`)

- **Problema:** implementar a DCT-II de 8 valores (eq. 1.81), base da `dct8x8`.
- **O que a IA propôs:** a função `dct1d`, a partir da eq. 1.81; a meu pedido, reescrita de forma mais simples.
- **Como verifiquei:**
  - teste com uma linha lisa (8 × 100): DC = 282,843 (= 100·√8) e os 7 AC = 0, como a teoria prevê;
  - compila sem avisos (`g++ -std=c++20 -Wall -Wextra`).
- **Pergunta minha: o π precisa de tantas casas decimais?** Teste com a linha lisa:

  | π | AC que aparecem |
  |---|---|
  | 3,14 | ≈ 0,2 (falsos) |
  | 3,1416 | ≈ 0,001 |
  | 3,14159265358979 | 0 |

  Conclusão: sim. Um π impreciso cria coeficientes AC falsos e a DCT deixa de ser reversível.
- **O que mudei:** pedi uma função da biblioteca em vez de escrever o π à mão. Passou a usar `std::numbers::pi`
  (C++20, `#include <numbers>`; o Makefile já usa `-std=c++20`). O teste da linha lisa dá o mesmo resultado.
- **Estava certo?** Sim (verificado pelo teste).
- **O que aprendi:**
  - a DCT compara a linha com 8 padrões de cosseno; numa linha lisa só o padrão liso (DC) "encaixa";
  - os −0,000 são erros de arredondamento do computador;
  - a precisão das constantes importa.
- **Teste extra:** a linha `0 0 0 0 255 255 255 255` dá o maior AC em X[1] (−326,8; o padrão lento) e os AC
  vão diminuindo (326 → 115 → 77 → 65): a compactação de energia a funcionar.

## Claude Code (Claude Opus 5.5) — DCT 2D (`idct1d`, `dct8x8`, `idct8x8` em `src/lossy_core.h`)

- **Problema:** substituir o STUB da DCT 8×8 (que só copiava o bloco).
- **O que a IA propôs:**
  - a `idct1d` (eq. 1.82);
  - a DCT 2D como DCT separável: DCT 1D nas 8 linhas e depois nas 8 colunas;
  - a inversa faz o mesmo com a `idct1d`;
  - teste em `tests/parte3/test_dct8x8.cpp`.
- **Como verifiquei** (`tests/parte3/test_dct8x8.cpp`):
  1. bloco liso (tudo 100): só o DC ≠ 0, com valor 800 (= 100 × 8);
  2. bloco metade escura / metade clara (igual em todas as linhas): só a 1.ª linha de coeficientes ≠ 0, porque
     não há variação na vertical;
  3. ida e volta (DCT → IDCT) num bloco qualquer: erro máximo 2,6·10⁻¹³, ou seja, a DCT é reversível;
  4. `make` compila o projeto todo sem avisos.
- **Estava certo?** Sim, à primeira (verificado pelos 3 testes).
- **O que aprendi:**
  - a DCT 2D faz-se com a 1D duas vezes (linhas e colunas);
  - num bloco que só varia na horizontal, só aparecem coeficientes na 1.ª linha;
  - a perda do codec não vem da DCT.

## Claude Code (Claude Opus 5.5) — primeira tabela -q → bpp → PSNR

- **Problema:** ver o codec com a DCT a funcionar numa imagem real.
- **O que a IA propôs:**
  - os testes passam a estar em duas pastas, `tests/parte3/correcao` e `tests/parte3/escolha`;
  - o script `tests/parte3/escolha/tabela_q.sh`: comprime e descomprime com vários `-q`, mede os bpp e a PSNR
    (com o `img_cmp`).
- **Resultados (lena 512×512, ainda sem YCbCr e com o `quality_to_step` provisório):**

  | q | PGM: bpp | PGM: PSNR (dB) | PPM: bpp | PPM: PSNR (dB) |
  |---|---|---|---|---|
  | 5 | 0,59 | 35,8 | 2,08 | 34,8 |
  | 50 | 1,11 | 38,8 | 4,15 | 38,0 |
  | 95 | 4,01 | 54,1 | 12,72 | 54,1 |
- **Estava certo?** O script tinha um erro: ler o cabeçalho com `grep` falhava em ficheiros binários. Foi
  corrigido com `head -c 200 | grep -a`.
- **O que aprendi / o que falta:**
  - o codec funciona: −q maior dá mais bpp e mais PSNR;
  - mesmo com `-q 5` a PSNR ainda é ~35 dB, porque o passo máximo (Δ = 24) é pequeno para coeficientes que
    chegam a ~1000. O mapeamento do `-q` tem de ser revisto (é uma experiência);
  - sem YCbCr, a cor custa ~3× os bpp da imagem cinzenta.

## Claude Code (Claude Opus 5.5) — mapeamento -q → Δ (`quality_to_step`)

- **Problema:** com a fórmula provisória, `-q 1` ainda dava 35,6 dB: o codec não chegava às taxas baixas.
- **O que a IA propôs:**
  - fórmula exponencial Δ = 2^(7 − 8(q−1)/99), que vai de 128 (q = 1) a 0,5 (q = 100); cada ~12 pontos de q o
    Δ passa a metade (≈ +6 dB);
  - opção de compilação `QMAP` (0 = linear, 1 = exponencial) e o script
    `tests/parte3/escolha/exp_qmap.sh`, que compila as duas versões e corre a tabela.
- **Resultados (lena PGM 512×512):**

  | | q = 1 | q = 50 | q = 100 |
  |---|---|---|---|
  | linear | 0,57 bpp / 35,6 dB | 1,11 / 38,8 | 6,55 / ∞ |
  | exponencial | 0,14 bpp / 27,9 dB | 1,72 / 41,3 | 5,56 / 80,5 |

  Na lena PPM a tendência é a mesma.
- **Como verifiquei:** com o mesmo bpp, as duas fórmulas dão a mesma PSNR (linear q = 1: 0,571 bpp, 35,60 dB;
  exponencial q = 30: 0,568 bpp, 35,55 dB).
- **Decisão:** exponencial (`QMAP=1` por omissão). Cobre de ~28 a ~80 dB, com os valores de q espalhados de forma
  regular. Com a linear, metade dos valores de q (1–50) ficava entre 35,6 e 38,8 dB.
- **O que aprendi:** o mapeamento do `-q` não torna o codec mais eficiente (a curva bpp × PSNR é a mesma). Só
  decide que pontos da curva o utilizador consegue escolher. Possível afinação: acima de q ≈ 85 a PSNR passa os
  55 dB, que é mais do que se vê.

## Claude Code (Claude Opus 5.5) — cor YCbCr (`forward_color`/`inverse_color`) e experiência E1

- **Problema:** o STUB comprimia R, G e B separadamente, sem conversão de cor.
- **O que a IA propôs:**
  - RGB → YCbCr com os coeficientes do JPEG (slides 16–18) e a inversa;
  - opção de compilação `COR` (0 = RGB, 1 = YCbCr);
  - teste `tests/parte3/correcao/test_cor.cpp`;
  - experiência `tests/parte3/escolha/exp_cor.sh`;
  - script `compara_rd.py`, que compara duas versões com o mesmo bpp por interpolação nas curvas.
- **Como verifiquei:**
  - o cinzento dá Cb = Cr = 0; o vermelho dá Cr = +127,5 e o azul dá Cb = +127,5 (o máximo);
  - ida e volta RGB → YCbCr → RGB com 140 608 cores: 0 diferenças;
  - `make` sem avisos e o teste da DCT continua OK.
- **Resultados E1 (ganho do YCbCr sobre o RGB com o mesmo bpp):**

  | imagem | 1 bpp | 2 bpp | 4 bpp | 8 bpp |
  |---|---|---|---|---|
  | lena | +1,03 dB | +0,49 | −0,05 | +0,17 |
  | peppers | +0,05 | −0,25 | −0,65 | −0,50 |
  | baboon | — | +1,50 | +0,73 | +0,63 |
  | airplane | +1,76 | +1,38 | +1,07 | +0,91 |
- **Estava certo?** A primeira comparação, com poucos pontos de `-q`, era enganadora (não dava para comparar com
  o mesmo bpp). Repeti com `-q` de 5 em 5 e interpolação.
- **Decisão:** YCbCr (`COR=1` por omissão). Ganha em 3 de 4 imagens, mais nas taxas baixas, e permite a seguir
  o 4:2:0 e um passo maior para a cor (E3).
- **O que aprendi:**
  - o ganho do YCbCr não é garantido na PSNR;
  - a inversa amplifica os erros do Cb e do Cr (×1,402 e ×1,772) quando volta a RGB, e é aí que se mede a PSNR;
  - o peppers, com cores muito saturadas, perde um pouco;
  - comparar codecs tem de ser sempre com o mesmo bpp, não com o mesmo `-q`.
