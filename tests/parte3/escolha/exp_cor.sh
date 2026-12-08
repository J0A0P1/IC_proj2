#!/usr/bin/env bash
#
# Experiencia E1: espaco de cor (forward_color/inverse_color em src/lossy_core.h)
#   COR=0 RGB   (cada canal R, G, B comprimido tal como esta)
#   COR=1 YCbCr (brilho + 2 cores, como no JPEG)
#
# usar (no terminal Linux/WSL, na pasta IC_proj2):
#   bash tests/parte3/escolha/exp_cor.sh                       (usa a lena.ppm de $IMGS)
#   bash tests/parte3/escolha/exp_cor.sh $IMGS/imgs-ppm/peppers.ppm ...
#
# as imagens do eLearning estao em Desktop/ic-trab2-docs (IMGS muda a pasta)
#
# compila o codec uma vez para cada opcao (em bin/cor0 e bin/cor1) e corre a tabela -q -> bpp -> PSNR
#

dir="$(dirname "$0")"
FLAGS="-std=c++20 -O2 -Wall -Wextra -Isrc"
IMGS="${IMGS:-../../../../ic-trab2-docs}"
imgs="$*"
[ -z "$imgs" ] && imgs="$IMGS/imgs-ppm/lena.ppm"

for m in 0 1; do
  mkdir -p bin/cor$m
  for p in img_lossy_enc img_lossy_dec img_cmp; do
    g++ $FLAGS -DCOR=$m src/$p.cpp -o bin/cor$m/$p || exit 1
  done
done

for img in $imgs; do
  for m in 0 1; do
    echo "=== COR=$m ($([ $m = 0 ] && echo RGB || echo YCbCr)) ==="
    BIN=bin/cor$m QS="10 30 50 70 90" bash "$dir/tabela_q.sh" "$img"
  done
  echo
done
