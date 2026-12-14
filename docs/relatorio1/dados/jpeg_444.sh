#!/bin/bash
#
# JPEG com a cor inteira (4:4:4) e Huffman otimizado, nas mesmas colunas do bench_lossy.sh
# usar (na pasta IC_proj2, depois do make): bash docs/relatorio1/dados/jpeg_444.sh imagens... > docs/relatorio1/dados/jpeg-444.csv
#
TMP=$(mktemp -d)
echo "imagem,codec,parametro,bytes,bpp,psnr_db,enc_s,enc_kib,dec_s,dec_kib"
for original in "$@"
do
  img=$TMP/$(basename "$original")
  cp "$original" "$img"
  for q in 5 10 20 30 40 50 60 70 80 90 95 100
  do
    /usr/bin/time -f '%e,%M' -o $TMP/e cjpeg -quality $q -sample 1x1 -optimize -outfile $TMP/c "$img"
    /usr/bin/time -f '%e,%M' -o $TMP/d djpeg -outfile $TMP/saida.${img##*.} $TMP/c
    bytes=$(stat -c %s $TMP/c)
    bpp=$(echo "8*$bytes/($(identify -format '%w*%h' "$img"))" | bc -l)
    psnr=$(./bin/img_cmp "$img" $TMP/saida.${img##*.} | awk '$1 == "all" { print $3 }')
    printf '%s,jpeg444,%s,%d,%.4f,%s,%s,%s\n' $(basename "$img") $q $bytes $bpp $psnr $(cat $TMP/e) $(cat $TMP/d)
  done
done
