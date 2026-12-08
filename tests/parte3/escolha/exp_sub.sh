#!/usr/bin/env bash
#
# Experiencia E1 (parte 2): subamostragem da cor (reduz_420/aumenta_420 em src/lossy_core.h)
#   SUB=0 4:4:4 (Cb e Cr inteiros)
#   SUB=1 4:2:0 (Cb e Cr com metade das linhas e metade das colunas)
#
# usar (no terminal Linux/WSL, na pasta IC_proj2):
#   bash tests/parte3/escolha/exp_sub.sh                       (usa a lena.ppm de $IMGS)
#   bash tests/parte3/escolha/exp_sub.sh $IMGS/imgs-ppm/peppers.ppm ...
#
# compila o codec uma vez para cada opcao (em bin/sub0 e bin/sub1) e corre a tabela -q -> bpp -> PSNR
# a comparacao justa (mesmo bpp) faz-se depois com:
#   python3 tests/parte3/escolha/compara_rd.py bin/sub0 bin/sub1 imagens...
#

dir="$(dirname "$0")"
FLAGS="-std=c++20 -O2 -Wall -Wextra -Isrc"
IMGS="${IMGS:-../../../../ic-trab2-docs}"
imgs="$*"
[ -z "$imgs" ] && imgs="$IMGS/imgs-ppm/lena.ppm"

for m in 0 1; do
  mkdir -p bin/sub$m
  for p in img_lossy_enc img_lossy_dec img_cmp; do
    g++ $FLAGS -DSUB=$m src/$p.cpp -o bin/sub$m/$p || exit 1
  done
done

for img in $imgs; do
  for m in 0 1; do
    echo "=== SUB=$m ($([ $m = 0 ] && echo 4:4:4 || echo 4:2:0)) ==="
    BIN=bin/sub$m QS="10 30 50 70 90" bash "$dir/tabela_q.sh" "$img"
  done
  echo
done
