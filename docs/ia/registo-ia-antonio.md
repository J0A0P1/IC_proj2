# Registo de uso de IA — António (Trabalho 2, Parte III)

Formato do grupo: problema → o que a IA propôs → como verifiquei → estava certo? → o que mudei → o que aprendi.

Nota (17 dezembro): na limpeza final tirámos do repositório o que o enunciado não pede: os testes de
`tests/parte3/correcao/` e o `tests/parte3/exemplo_bloco.cpp`. Não foram apagados, estão na pasta `IC_proj2_extra`,
fora do projeto. As entradas abaixo ficam como foram escritas, com os caminhos da altura.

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
  - teste em `tests/parte3/test_dct8x8.cpp` (mais tarde em `correcao/`, hoje fora do projeto).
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

## Claude Code (Claude Opus 5.5) — subamostragem 4:2:0 (`reduz_420`, `aumenta_420` em `src/lossy_core.h`)

- **Problema:** guardar o Cb e o Cr com metade das linhas e metade das colunas (4:2:0), para gastar menos bits na
  cor.
- **O que a IA propôs:**
  - opção `SUB` (0 = 4:4:4, 1 = 4:2:0), que só atua com YCbCr e nos planos de cor;
  - `reduz_420`: cada valor é a média de um quadrado 2×2; com tamanho ímpar repete a última linha ou coluna;
  - `aumenta_420`: repete cada valor nos 4 píxeis do seu quadrado;
  - teste `tests/parte3/correcao/test_420.cpp`.
- **Como verifiquei** (previ os resultados à mão antes de correr):
  1. plano 4×4 → 2×2 dá 3, 10, 1 e 40 (as médias dos 4 quadrados), como previsto;
  2. plano 3×3 (ímpar) → 2×2 dá 3; 4,5; 7,5 e 9;
  3. com cada quadrado 2×2 liso, reduzir e aumentar devolve o original com erro 0.
- **Estava certo?** Sim. Uma referência a páginas dos slides no comentário foi retirada, por não estar confirmada.
- **O que aprendi:**
  - o 4:2:0 só perde informação onde a cor varia dentro de um quadrado 2×2 (no teste 1, o quadrado 50, 70, 30, 10
    ficou 40 em todos);
  - onde a cor é lisa não perde nada.

## Claude Code (Claude Opus 5.5) — 4:2:0 no codec (`src/lossy_codec.h`) e experiência E1 (parte 2)

- **Problema:** ligar o 4:2:0 ao codec e ver se compensa.
- **O que a IA propôs:**
  - no codificador, depois do `forward_color`, os planos de cor passam pelo `reduz_420`; o ciclo dos blocos usa as
    linhas e as colunas de cada plano (antes usava sempre as da imagem);
  - no descodificador, cada plano é criado com o seu tamanho e, no fim, passa pelo `aumenta_420`;
  - script `tests/parte3/escolha/exp_sub.sh`, que compila `bin/sub0` e `bin/sub1`.
- **Como verifiquei** (previsões feitas antes de correr, e todas confirmadas):
  1. com `SUB=0`, a lena q = 50 dá exatamente o mesmo que antes (122 673 bytes, 37,37 dB);
  2. com `SUB=1`, a lena PPM gasta menos (68 482 bytes);
  3. a lena PGM (cinzenta) dá igual com e sem 4:2:0;
  4. uma imagem 333×211 (tamanho ímpar) codifica e descodifica sem erros;
  5. `make` sem avisos.
- **Resultados** (ganho do 4:2:0 com o mesmo bpp, `compara_rd.py bin/sub0 bin/sub1`):

  | imagem | 0,5 bpp | 1 bpp | 2 bpp | 4 bpp | 8 bpp |
  |---|---|---|---|---|---|
  | lena | +0,41 dB | +0,01 | −0,41 | −0,95 | — |
  | peppers | −0,37 | −1,60 | −1,81 | −2,78 | — |
  | baboon | — | +0,43 | +0,49 | −0,49 | −7,66 |
  | airplane | −0,19 | −1,76 | −3,74 | −6,76 | — |
- **Estava certo?** A hipótese inicial ("ganho grande nas taxas baixas") **estava errada**: o ganho só aparece nas
  taxas mais baixas da lena e do baboon, e é pequeno.
- **Decisão:** **sem 4:2:0** (`SUB=0` por omissão). O código fica, para mostrar a experiência.
- **O que aprendi:**
  - o 4:2:0 deita fora detalhe da cor que nunca mais volta, e a PSNR em RGB fica com um teto (o baboon não passa dos
    ~29,5 dB);
  - o 4:2:0 é uma escolha para o **olho**, não para a PSNR;
  - com o mesmo Δ, o Cb e o Cr inteiros já custam poucos bits, por isso a poupança é pequena.

## Claude Code (Claude Opus 5.5) — justificar a codificação de entropia (`src/lossy_entropy.h`)

- **Problema:** a codificação de entropia (zigzag, `last`, DC por diferença, bandas) só estava justificada por
  argumento, e o enunciado pede que todas as decisões sejam justificadas experimentalmente.
- **O que a IA propôs:**
  - opções de compilação `ZIGZAG`, `LAST`, `DCDIF` e `BANDAS`, para desligar cada peça;
  - script `tests/parte3/escolha/exp_entropia.sh`.
  - Como a entropia não perde nada, com o mesmo `-q` a imagem é igual e basta comparar os bytes. O script confirma
    que as imagens descodificadas são iguais.
- **Base na matéria:**
  - slide 35: o DC é previsto a partir do bloco anterior;
  - slide 40: o zigzag agrupa os zeros;
  - slide 41: o EOB marca o fim do bloco;
  - notas p. 90: o Golomb é ótimo para fontes geométricas.
- **Previsões (antes de correr):** sem cada peça, mais bytes; sem `last`, muitos mais.
- **Resultados** (5 imagens, bytes a mais sem cada peça):

  | sem | q = 25 | q = 50 | q = 75 |
  |---|---|---|---|
  | zigzag | +11,1 % | +3,5 % | +2,1 % |
  | `last` | +184 % | +10,5 % | **−2,5 %** |
  | DC por diferença | +5,6 % | +1,5 % | +0,7 % |
  | bandas | +1,7 % | +5,3 % | +5,4 % |
- **Estava certo?** Quase: com `q = 75`, sem `last` fica 2,5 % mais pequeno. Nas taxas altas há poucos zeros no fim
  do bloco, e escrever o `last` custa mais do que poupa.
- **Decisão:** fica tudo ligado. O `last` ganha muito nas taxas baixas e médias e perde pouco nas altas.

## Claude Code (Claude Opus 5.5) — tamanho do bloco e DCT dos slides

- **Problema:** justificar o bloco 8×8 com uma experiência e confirmar a DCT com o exemplo dos slides.
- **O que a IA propôs:**
  - `tests/parte3/correcao/test_dct_slides.cpp`: o bloco do slide 30, comparado com os coeficientes do slide 31;
  - `tests/parte3/escolha/exp_bloco.cpp`. O codec só tem blocos 8×8, por isso a experiência repete a cadeia para
    N = 4, 8, 16 e 32 com um codificador **ideal**: a entropia de 1.ª ordem, com o DC por diferença e os AC em 15
    bandas de frequência (o mesmo modelo para todos os N). Mede a PSNR com o mesmo bpp e o tempo da DCT.
- **Como verifiquei:**
  - os 64 coeficientes da nossa DCT, arredondados, são **iguais aos do slide 31**;
  - a DCT genérica do `exp_bloco` com N = 8 dá o mesmo que a `dct8x8` (diferença 2,8·10⁻¹⁴).
- **Previsão:** maior bloco, melhor compactação, mas com ganhos cada vez menores; o tempo cresce com N.
- **Resultados** (plano Y, PSNR com o mesmo bpp):

  | imagem | 4×4 → 8×8 | 8×8 → 16×16 | 16×16 → 32×32 |
  |---|---|---|---|
  | lena (0,25 / 1 bpp) | +2,19 / +0,96 dB | +0,72 / +0,24 | +0,04 / −0,14 |
  | peppers | +1,65 / +0,45 | +0,50 / +0,08 | −0,31 / −0,26 |
  | baboon (0,5 / 1 bpp) | +0,59 / +0,52 | +0,24 / +0,20 | +0,04 / 0,00 |
  | airplane | +1,81 / +0,78 | +0,51 / +0,14 | −0,07 / −0,29 |

  Tempo da DCT + IDCT na lena: 5 ms (4×4), 6 ms (8×8), 11 ms (16×16), 19 ms (32×32).
- **Estava certo?** Sim. A passagem de 4×4 para 8×8 ganha muito. De 8×8 para 16×16 ganha pouco (sobretudo em
  0,25 bpp), com o dobro do tempo. Com 32×32 já perde.
- **Decisão:** 8×8.
  - tem quase todo o ganho, com metade do tempo do 16×16;
  - erros mais localizados (o efeito de bloco e o *ringing* ficam em zonas pequenas, slide 42);
  - é o tamanho do JPEG (slide 34).

## Claude Code (Claude Opus 5.5) — item 7: script de comparação com a família JPEG (`scripts/bench_lossy.sh`)

- **Problema:** medir bpp, PSNR, tempo e memória do nosso codec, do JPEG (`cjpeg`), do JPEG 2000 (`opj_compress`) e
  do JPEG-XL (`cjxl`), com vários parâmetros por codec, para desenhar as curvas taxa-distorção.
- **O que a IA propôs:** um script em dois passos (primeiro só o nosso codec, depois os outros três), com a mesma
  medição do `bench_lossless.py` do grupo (`/usr/bin/time`, uma linha CSV por execução). O JPEG 2000 não tem
  qualidade, por isso recebe a taxa de compressão `-r` = bpp do original / bpp pretendido.
- **Como verifiquei:** a linha `-q 50` da lena PPM dá os mesmos 122673 bytes e 37,3678 dB do teste à mão; o JPEG 2000
  fica nos bpp pedidos (1,0001 para 1 bpp).
- **Previsão:** o JPEG 2000 e o JPEG-XL acima do nosso; o nosso acima do JPEG em PSNR (o JPEG usa 4:2:0 e matrizes
  feitas para o olho).
- **Estava certo?** Na lena, sim nos dois primeiros. Contra o JPEG, o nosso empata nas taxas baixas e só ganha nas
  médias e altas (o JPEG PPM não passa de ~36 dB). Erro da IA: previu 6 pontos do JPEG 2000 na PGM e foram 7 (o alvo
  de 6 bpp também está abaixo de 8); esse ponto sai sem perdas (PSNR infinita).
- **Correções depois da primeira corrida (19 imagens):**
  - o `opj_compress` usa por omissão a wavelet 5/3 (a do modo sem perdas). Com `-I` (9/7) o JPEG 2000 ganha 0,4 a
    2,4 dB; passei a usar `-I` para a comparação ser justa;
  - o script passou a copiar cada imagem para `/tmp`: ler de `/mnt/c` atrasava os codecs rápidos (JPEG 0,07 s em vez
    de 0,00 s).

## Claude Code (Claude Opus 5.5) — tabela de cossenos na DCT (`prepara_tabela` em `src/lossy_core.h`)

- **Problema:** o nosso codificador demorava 0,57 s na lena PPM, e o JPEG 0,00 s. Não era do disco (o mesmo tempo em
  `/tmp`). A `dct1d` e a `idct1d` calculavam 64 cossenos em cada chamada: ~12,6 milhões só no codificador.
- **O que a IA propôs:** calcular os 64 valores `C[k][n]` uma só vez (já com a escala e o α(0)). A `dct1d` soma ao
  longo de uma linha da tabela e a `idct1d` ao longo de uma coluna (a inversa da DCT é a transposta).
- **Previsão:** os mesmos bytes e a mesma PSNR (são as mesmas contas) e o tempo abaixo de 0,1 s.
- **Resultado:** lena PPM `-q 50`: 122673 bytes e 37,3678 dB (iguais), **0,022 s** (26× mais rápido); a PGM também
  igual (56186 bytes, 41,3256 dB). Testes da DCT (incluindo o dos slides), da cor e do 4:2:0 OK; `make` sem avisos.

## Claude Code (Claude Opus 5.5) — item 7: resultados (`scripts/compara_lossy.py`)

- **Como:** 19 imagens (12 PPM, 7 PGM), `resultados/benchmark-lossy.csv`; PSNR de cada codec com o mesmo bpp por
  interpolação linear (como o `compara_rd.py`), diferença para o nosso (positivo = melhor que o nosso).
- **Média da diferença (dB):**

  | | 0,5 bpp | 1 bpp | 2 bpp | 4 bpp |
  |---|---|---|---|---|
  | JPEG (PPM / PGM) | −0,17 / −0,47 | −0,70 / −2,39 | −1,92 / −2,08 | −2,83 / — |
  | JPEG 2000 | +3,28 / +2,47 | +2,57 / +0,99 | +2,31 / −1,00 | +2,41 / — |
  | JPEG-XL | +2,22 / +2,09 | +1,42 / +1,62 | +0,62 / +1,60 | −0,19 / — |

- **Leitura:** o JPEG fica abaixo (4:2:0 e matrizes feitas para o olho, não para a PSNR); o JPEG 2000 e o JPEG-XL
  ficam acima, sobretudo nas taxas baixas. Exceção: em PGM com zonas lisas (bird, sample-1920x1280) o nosso passa o
  JPEG 2000 a 1–2 bpp.
- **Tempo e memória (média por execução, PPM):** nosso 0,03 s / 16 MiB a codificar; JPEG 0,00 s / 2,5 MiB; JPEG 2000
  0,09 s / 13 MiB; JPEG-XL 0,09 s / 44 MiB. O nosso guarda os planos inteiros em `double`, por isso usa mais memória
  que o JPEG.
- **Limite:** uma só execução por ponto e o `/usr/bin/time` só tem centésimos de segundo.

## Claude Code (Claude Opus 5.5) — simplificar `lossy_entropy.h`, `lossy_codec.h` e `quantize`/`dequantize`

- **Problema:** a codificação de entropia e a cola do codec vinham da base do grupo, num estilo diferente do meu
  (`? :` encadeados, nomes em inglês, ciclos numa só linha). Precisava de as conseguir explicar linha a linha.
- **O que a IA propôs:** reescrever no meu estilo, **sem mudar o que fazem**: escadas de `if`, nomes em português
  (`escreve`, `le`, `dc_anterior`, `previsao`), os 3 passos do bloco marcados com comentários. Mantém os nomes
  usados por outros ficheiros (`BlockCoder`, `Block`, `kZigzag`, `band`). O `golomb.h` e o `bit_stream.h` ficaram
  iguais, porque a Parte II também os usa.
- **Como verifiquei:** md5 do ficheiro comprimido e da imagem descodificada **antes e depois**, em 4 imagens × 3
  qualidades × as 5 versões da experiência da entropia: as 60 iguais. Tempos iguais (lena PPM 0,02 s; PGM
  1920×1280 0,08 s). `make` sem avisos, testes OK, `exemplo_bloco` com os mesmos 61 bits (hoje fora do projeto).
- **Previsão:** a mesma saída e a mesma velocidade (com `-O2`, um `if` e um `? :` dão o mesmo código). Certa.

## Claude Code (Claude Opus 5.5) — passo em imagens de 16 bits (`quality_to_step` em `src/lossy_core.h`)

- **Problema:** em 16 bits o Δ era o de 8 bits × 256, por isso com `-q 100` ainda era 128. Três das quatro imagens RAW
  do eLearning usam só uma parte pequena da escala (na `jkt`, 98 % dos píxeis estão entre 1190 e 1368), e quase todo o
  detalhe ia a zero, mesmo com a qualidade máxima. O problema foi encontrado pela IA, numa revisão do codec.
- **O que a IA propôs:** Δ = 2^(15 − 16(q−1)/99) em 16 bits: de 32768 (q = 1, como antes) a 0,5 (q = 100). Em 8 bits
  a fórmula fica igual. Usar o valor máximo da imagem não chegava: em três destes RAW é 65535.
- **Como verifiquei** (testes corridos pela IA, versão antiga contra a nova):
  - 8 bits: 19 imagens × 5 qualidades, os 95 ficheiros comprimidos **iguais byte a byte**, por isso os resultados do
    item 7 continuam válidos;
  - 16 bits: as 4 imagens RAW e um PGM de 12 bits codificam e descodificam sem erros;
  - os testes da DCT, da cor e do 4:2:0 passam; `make` sem avisos.
- **Resultados com `-q 100`** (erro médio = média de |original − descodificado|):

  | imagem | antes: bpp / erro médio | depois: bpp / erro médio |
  |---|---|---|
  | ERIS | 5,43 / 29,5 | 13,43 / 0,0 |
  | int20040906 | 0,15 / 13,9 | 7,49 / 0,0 |
  | jkt19980403 | 0,14 / 7,3 | 6,39 / 0,0 |
  | wht19951018 | 0,12 / 6,3 | 5,61 / 0,0 |

- **Estava certo?** Sim. O preço: em 16 bits, o mesmo `-q` (acima de 1) dá agora ficheiros maiores. Com `-q 100` ficam
  maiores do que os do codec sem perdas (a `jkt` precisa de ~5,3 bpp), por isso aí compensa usar o sem perdas.
- **Limite:** tal como na experiência do `-q`, isto não torna o codec mais eficiente; só permite chegar a qualidades
  que antes não se alcançavam.

## Claude Code (Claude Opus 5.5) — JPEG com a cor inteira (item 7)

- **Problema:** o `cjpeg` usa 4:2:0 por omissão e o nosso codec guarda a cor inteira, por isso a comparação
  favorecia-nos. Foi a IA que o notou, na revisão do codec.
- **O que a IA propôs:** medir também o JPEG com `-sample 1x1 -optimize`, nas mesmas 19 imagens.
- **Resultado** (JPEG face ao nosso, PPM, com o mesmo bpp): +0,43 dB a 0,5 bpp, +0,16 a 1 bpp, −0,53 a 2 bpp e −0,84 a
  4 bpp. Com 4:2:0 era −0,17, −0,70, −1,92 e −2,83.
- **Estava certo?** Sim: nas PPM, boa parte da nossa vantagem vinha do 4:2:0.

## Claude Code (Claude Opus 5.5) — guião de estudo e texto dos relatórios

- **Problema:** preparar a defesa e escrever a Parte III dos Relatórios 1 e 2.
- **O que a IA fez:** atualizou o guião de estudo e deu uma proposta de texto, a partir deste registo e dos CSV, que
  depois mudámos à nossa maneira (cortes, só o que o enunciado pede, a nossa forma de escrever, como em MDRS).
- **Atualização (17 dezembro):** a IA também completou os dois relatórios do grupo:
  - **o que escrever:** fez a lista do que o enunciado pede no Relatório 1 (item 8), propôs a estrutura com um
    ficheiro por parte e encurtou a Parte III de 5 para 2 páginas;
  - **a matéria:** ligou cada decisão às notas (cap. 4, 1.1.2 e eq. 1.7, 5.1.7, 6.3, 1.4.2) e aos slides;
  - **a Parte I e a introdução e conclusão:** escreveu-as a partir do código, do guião de defesa e do registo do João,
    depois de voltar a medir os números nas imagens;
  - **erros na proposta:** a `jkt` com 6,40 bpp (o valor é 6,39); e na Parte I a frase "a baboon é a imagem de 8 bits
    que menos ganha com as diferenças", quando na tabela a us000029.7 ganha ainda menos (cerca de 0,5 bits).
    Corrigido para "entre as imagens naturais, a baboon é a que ganha menos". Apanhado ao comparar o texto com a tabela;
  - **Relatório 1 refeito:** com o limite de 12 páginas, mais completo, depois simplificado para só o que os itens 6 e
    7 pedem; as figuras são só as que saem dos programas e scripts do projeto; manual testado num clone limpo;
  - **limpeza do projeto:** o `exemplo_bloco.cpp`, a pasta `correcao/` e os ficheiros temporários de `bin/` foram
    mudados para `IC_proj2_extra` (sem apagar); juntámos `make deps` e um `README.md` como no Projeto 1. Depois
    disso, `make -B` sem avisos e os dois codecs a dar os mesmos resultados.
- **Como verifiquei:** (a preencher depois de reler os dois relatórios)
- **O que aprendi:** (a preencher)
