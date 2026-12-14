#!/bin/bash
#
# bench_lossy.sh -- Parte III, item 7: o nosso codec com perdas contra a familia JPEG
#
# uso (na pasta IC_proj2, depois do make):
#   scripts/bench_lossy.sh imagem.ppm imagem.pgm ... > resultados/benchmark-lossy.csv
#
# uma linha por (imagem, codec, parametro):
#   bytes do ficheiro comprimido, bpp, PSNR (img_cmp, linha all),
#   tempo (s) e memoria maxima (KiB) do codificador e do descodificador (/usr/bin/time, como no bench_lossless.py)
#

#
# parametro de cada codec (do pior para o melhor):
#   nosso  img_lossy_enc -q Q            Q em QS
#   jpeg   cjpeg -quality Q              Q em QS (por omissao usa 4:2:0 e as matrizes do JPEG)
#   jxl    cjxl -q Q                     Q em QS
#   j2k    opj_compress -r R -I          R = bpp do original / bpp pretendido, bpp pretendido em BPPS
#          (o JPEG 2000 nao tem qualidade: recebe a taxa de compressao)
#          -I = wavelet 9/7; a 5/3 (por omissao) e a do modo sem perdas e da 0.4 a 2.4 dB menos (testado em
#          bird, lena PGM/PPM e peppers a 0.5, 1 e 2 bpp)
#
QS="5 10 20 30 40 50 60 70 80 90 95"
BPPS="0.25 0.5 1 2 3 4 6 8 12"

TMP=$(mktemp -d)
trap 'rm -rf $TMP' EXIT

#
# Corre um codec com um parametro numa imagem e escreve uma linha do CSV
#   $1 imagem   $2 codec   $3 parametro
#
mede()
{
  local img=$1 codec=$2 p=$3
  local ext=${img##*.}          # ppm ou pgm: o descodificado tem o mesmo formato
  local c=$TMP/comprimido
  local d=$TMP/descodificado.$ext
  local enc dec
  case $codec in
    nosso) enc=(./bin/img_lossy_enc -q $p $img $c)
           dec=(./bin/img_lossy_dec $c $d) ;;
    jpeg)  enc=(cjpeg -quality $p -outfile $c $img)
           dec=(djpeg -outfile $d $c) ;;
    jxl)   c=$c.jxl                     # o cjxl e o djxl precisam da extensao
           enc=(cjxl $img $c -q $p --quiet)
           dec=(djxl $c $d --quiet) ;;
    j2k)   c=$c.j2k                     # o opj escolhe o formato pela extensao
           enc=(opj_compress -i $img -o $c -r $p -I)   # -I: wavelet 9/7 (a de perdas; sem -I usa a 5/3 sem perdas)
           dec=(opj_decompress -i $c -o $d) ;;
  esac
  /usr/bin/time -f '%e,%M' -o $TMP/t_enc "${enc[@]}" > /dev/null || return
  /usr/bin/time -f '%e,%M' -o $TMP/t_dec "${dec[@]}" > /dev/null || return
  local bytes=$(stat -c %s $c)
  local pixeis=$(identify -format '%w*%h' $img)
  local bpp=$(echo "8*$bytes/($pixeis)" | bc -l)
  local psnr=$(./bin/img_cmp $img $d | awk '$1 == "all" { print $3 }')
  printf '%s,%s,%s,%d,%.4f,%s,%s,%s\n' $(basename $img) $codec $p $bytes $bpp $psnr $(cat $TMP/t_enc) $(cat $TMP/t_dec)
}

echo "imagem,codec,parametro,bytes,bpp,psnr_db,enc_s,enc_kib,dec_s,dec_kib"
for original in "$@"
do
  # copia a imagem para o disco do Linux: ler de /mnt/c (disco do Windows, no WSL) e lento e estragava os tempos
  img=$TMP/$(basename $original)
  cp $original $img
  for codec in nosso jpeg jxl
  do
    for q in $QS
    do
      mede $img $codec $q
    done
  done
  bpp_orig=8                          # PGM de 8 bits: 1 canal
  if [ ${img##*.} = ppm ]
  then
    bpp_orig=24                       # PPM de 8 bits: 3 canais
  fi
  for alvo in $BPPS
  do
    if [ $(echo "$alvo < $bpp_orig" | bc) -eq 1 ]   # so taxas abaixo do original
    then
      mede $img j2k $(echo "scale=2; $bpp_orig / $alvo" | bc)
    fi
  done
done
