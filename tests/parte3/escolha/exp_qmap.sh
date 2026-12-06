#!/usr/bin/env bash
#
# Experiencia: mapeamento -q -> delta (quality_to_step em src/lossy_core.h)
#   QMAP=0 linear:      delta = (101 - q) / 4
#   QMAP=1 exponencial: delta = 2^(7 - 8 (q - 1) / 99)
#
# usar (no terminal Linux/WSL, na pasta IC_proj2):
#   bash tests/parte3/escolha/exp_qmap.sh imgs-pgm8/lena.pgm
#
# compila o codec uma vez para cada formula (em bin/qmap0 e bin/qmap1) e corre a tabela -q -> bpp -> PSNR
#

img="${1:-imgs-pgm8/lena.pgm}"
dir="$(dirname "$0")"
FLAGS="-std=c++20 -O2 -Wall -Wextra -Isrc"

for m in 0 1; do
  mkdir -p bin/qmap$m
  for p in img_lossy_enc img_lossy_dec img_cmp; do
    g++ $FLAGS -DQMAP=$m src/$p.cpp -o bin/qmap$m/$p || exit 1
  done
  echo "=== QMAP=$m ($([ $m = 0 ] && echo linear || echo exponencial)) ==="
  BIN=bin/qmap$m QS="1 10 20 30 40 50 60 70 80 90 100" bash "$dir/tabela_q.sh" "$img"
  echo
done
