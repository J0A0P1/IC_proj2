#!/usr/bin/env bash
#
# Tabela -q -> bpp -> PSNR do codec com perdas, para uma imagem.
#
# usar (no terminal Linux/WSL, na pasta IC_proj2, depois de "make"):
#   bash tests/parte3/escolha/tabela_q.sh imagem.ppm
#
# para cada -q: comprime, descomprime, mede o tamanho (bpp) e compara com o original (PSNR, com o img_cmp)
#

img="$1"
if [ -z "$img" ] || [ ! -f "$img" ]; then
  echo "usar: bash tests/parte3/escolha/tabela_q.sh imagem.ppm"
  exit 1
fi
BIN="${BIN:-./bin}"                               # pasta dos programas (as experiencias usam outras)
QS="${QS:-5 10 25 50 75 90 95}"                   # valores de -q a testar

tmp=$(mktemp -d)                                  # pasta temporaria para os ficheiros comprimidos
ext="${img##*.}"                                  # extensao da imagem (ppm ou pgm)

# linhas e colunas: 2.a linha util do cabecalho PPM/PGM (largura altura)
read -r cols rows < <(head -c 200 "$img" | grep -a -v '^#' | sed -n '2p')

echo "imagem: $img (${cols}x${rows})"
printf "%5s %10s %8s %10s\n" "q" "bytes" "bpp" "PSNR(dB)"
for q in $QS; do
  "$BIN"/img_lossy_enc -q "$q" "$img" "$tmp/c.bin"           # comprimir
  "$BIN"/img_lossy_dec "$tmp/c.bin" "$tmp/d.$ext"            # descomprimir
  bytes=$(stat -c %s "$tmp/c.bin")                           # tamanho do comprimido
  bpp=$(echo "8 * $bytes / ($rows * $cols)" | bc -l)         # bpp = 8 x bytes / (linhas x colunas)
  psnr=$("$BIN"/img_cmp "$img" "$tmp/d.$ext" | awk '$1 == "all" { print $3 }')
  printf "%5s %10s %8.3f %10s\n" "$q" "$bytes" "$bpp" "$psnr"
done
rm -rf "$tmp"
