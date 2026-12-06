# Testes da Parte III (codec com perdas)

Correr sempre a partir da pasta `IC_proj2`, no terminal Linux (WSL).

## `correcao/` — o código está certo?

Testes com casos cujo resultado já se conhece. Resultado: passa / não passa.

| Teste | O que verifica |
|---|---|
| `test_dct.cpp` | `dct1d`: linha lisa → só o DC ≠ 0; aceita 8 píxeis na linha de comando |
| `test_dct8x8.cpp` | `dct8x8`/`idct8x8`: bloco liso, bloco com variação só horizontal, ida e volta sem erro |
| `test_cor.cpp` | `forward_color`/`inverse_color`: cores conhecidas e ida e volta RGB → YCbCr → RGB sem diferenças |

```bash
g++ -std=c++20 -Wall -Wextra -Isrc -o bin/test_dct8x8 tests/parte3/correcao/test_dct8x8.cpp
./bin/test_dct8x8
```

## `escolha/` — esta decisão é a melhor?

Experiências que justificam as decisões do codec (o enunciado pede que todas as decisões sejam
justificadas experimentalmente). Resultado: tabela ou curva bpp × PSNR, que vai para o relatório.

`tabela_q.sh imagem` — tabela -q → bytes → bpp → PSNR de uma imagem (base de todas as experiências):

```bash
make && bash tests/parte3/escolha/tabela_q.sh imgs-ppm/lena.ppm
```

| Experiência | Decisão | Estado |
|---|---|---|
| E1 | cor: RGB vs YCbCr — `exp_cor.sh` + `compara_rd.py bin/cor0 bin/cor1 ...` | **feito**: YCbCr (4:2:0 por fazer) |
| E2 | matriz de quantização: uniforme vs JPEG vs suave | por fazer |
| E3 | passo maior para Cb/Cr | por fazer |
| E4 | zona morta no `quantize` | por fazer |
| E5 | reconstrução puxada para zero no `dequantize` | por fazer |
| Q | mapeamento do `-q` (linear vs exponencial) — `exp_qmap.sh` | **feito**: exponencial |
| — | tamanho do bloco | por fazer |
