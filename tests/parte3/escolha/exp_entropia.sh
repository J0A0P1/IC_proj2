#!/usr/bin/env bash
#
# Experiencia: as partes da codificacao de entropia (src/lossy_entropy.h)
#   base    = tudo ligado (zigzag + last + DC por diferenca + 4 bandas de AC)
#   ZIGZAG=0 ordem linha a linha em vez de zigzag
#   LAST=0   sem last (escreve sempre os 64 coeficientes)
#   DCDIF=0  DC tal como esta (sem diferenca para o bloco anterior)
#   BANDAS=0 um so k para todos os AC
#
# a entropia nao perde nada: com o mesmo -q a imagem descodificada e IGUAL em todas as versoes (mesma PSNR),
# por isso basta comparar o tamanho do ficheiro com o mesmo -q
#
# usar (no terminal Linux/WSL, na pasta IC_proj2):
#   bash tests/parte3/escolha/exp_entropia.sh
#

IMGS="${IMGS:-../../../../ic-trab2-docs}"
FLAGS="-std=c++20 -O2 -Wall -Wextra -Isrc"
imgs="$IMGS/imgs-ppm/lena.ppm $IMGS/imgs-ppm/peppers.ppm $IMGS/imgs-ppm/baboon.ppm $IMGS/imgs-ppm/airplane.ppm $IMGS/imgs-pgm8/lena.pgm"
QS="25 50 75"
VERSOES="base ZIGZAG LAST DCDIF BANDAS"

# compilar uma versao por opcao (a "base" tem tudo ligado)
for v in $VERSOES; do
  mkdir -p bin/ent_$v
  D=""
  [ $v != base ] && D="-D$v=0"
  for p in img_lossy_enc img_lossy_dec; do
    g++ $FLAGS $D src/$p.cpp -o bin/ent_$v/$p || exit 1
  done
done

printf "%-8s" "versao"
for q in $QS; do printf "%22s" "q=$q bytes (vs base)"; done
printf "\n"

declare -A base
for v in $VERSOES; do
  printf "%-8s" $v
  for q in $QS; do
    total=0
    for img in $imgs; do
      bin/ent_$v/img_lossy_enc -q $q $img bin/ent.icy || exit 1
      total=$((total + $(stat -c %s bin/ent.icy)))
      # confirmar que a imagem descodificada e igual a da base (a entropia nao perde nada)
      if [ $v = base ]; then
        bin/ent_base/img_lossy_dec bin/ent.icy bin/ent_base_${q}_$(basename $img) || exit 1
      else
        bin/ent_$v/img_lossy_dec bin/ent.icy bin/ent_out || exit 1
        cmp -s bin/ent_out bin/ent_base_${q}_$(basename $img) || echo " [imagem diferente!]"
      fi
    done
    [ $v = base ] && base[$q]=$total
    pct=$(echo "scale=1; 100 * ($total - ${base[$q]}) / ${base[$q]}" | bc)
    printf "%14d (%+6s%%)" $total $pct
  done
  printf "\n"
done
rm -f bin/ent.icy bin/ent_out bin/ent_base_*
