# Testes da Parte III (codec com perdas)

Correr sempre a partir da pasta `IC_proj2`, no terminal Linux (WSL).

## `correcao/` — o código está certo?

Testes com casos cujo resultado já se conhece. Resultado: passa / não passa.

| Teste | O que verifica |
|---|---|
| `test_dct.cpp` | `dct1d`: linha lisa → só o DC ≠ 0; aceita 8 píxeis na linha de comando |
| `test_dct8x8.cpp` | `dct8x8`/`idct8x8`: bloco liso, bloco com variação só horizontal, ida e volta sem erro |
| `test_dct_slides.cpp` | `dct8x8` com o bloco do slide 30: os 64 coeficientes iguais aos do slide 31 |
| `test_420.cpp` | `reduz_420`/`aumenta_420`: médias de quadrados 2×2, tamanho ímpar, quadrados lisos voltam sem erro |
| `test_cor.cpp` | `forward_color`/`inverse_color`: cores conhecidas e ida e volta RGB → YCbCr → RGB sem diferenças |

```bash
g++ -std=c++20 -Wall -Wextra -Isrc -o bin/test_dct8x8 tests/parte3/correcao/test_dct8x8.cpp
./bin/test_dct8x8
```

`exemplo_bloco.cpp` (fora das pastas) mostra um bloco 8×8 a passar por todo o codec, dos píxeis aos bits e de volta:

```bash
g++ -std=c++20 -Wall -Wextra -Isrc -o bin/exemplo_bloco tests/parte3/exemplo_bloco.cpp
./bin/exemplo_bloco 50
```

## `escolha/` — esta decisão é a melhor?

Experiências que justificam as decisões do codec (o enunciado pede que todas as decisões sejam
justificadas experimentalmente). Resultado: tabela ou curva bpp × PSNR, que vai para o relatório.

`tabela_q.sh imagem` — tabela -q → bytes → bpp → PSNR de uma imagem (base de todas as experiências):

As imagens do eLearning estão em `Desktop/ic-trab2-docs` (`imgs-pgm8`, `imgs-ppm`, `imgs-raw16`).
A partir de `IC_proj2` o caminho é `../../../../ic-trab2-docs`:

```bash
IMGS=../../../../ic-trab2-docs
make && bash tests/parte3/escolha/tabela_q.sh $IMGS/imgs-ppm/lena.ppm
python3 tests/parte3/escolha/compara_rd.py bin/cor0 bin/cor1 $IMGS/imgs-ppm/lena.ppm $IMGS/imgs-ppm/peppers.ppm
```

| Experiência | Decisão | Estado |
|---|---|---|
| E1 | cor: RGB vs YCbCr — `exp_cor.sh` + `compara_rd.py bin/cor0 bin/cor1 ...` | **feito**: YCbCr |
| E1b | 4:4:4 vs 4:2:0 — `exp_sub.sh` + `compara_rd.py bin/sub0 bin/sub1 ...` | **feito**: sem 4:2:0 (perde na PSNR) |
| E2 | matriz de quantização: uniforme vs JPEG vs suave | não feito (trabalho futuro) |
| E3 | passo maior para Cb/Cr | não feito (trabalho futuro) |
| E4 | zona morta no `quantize` | não feito (trabalho futuro) |
| E5 | reconstrução puxada para zero no `dequantize` | não feito (trabalho futuro) |
| Q | mapeamento do `-q` (linear vs exponencial) — `exp_qmap.sh` | **feito**: exponencial |
| B | tamanho do bloco (4, 8, 16, 32) — `exp_bloco.cpp` (codificador ideal) | **feito**: 8×8 |
| H | entropia: zigzag, `last`, DC por diferença, bandas — `exp_entropia.sh` | **feito**: tudo ligado |
