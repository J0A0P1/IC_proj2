# IC 2026/27 — Projeto 2: codecs de imagem

Linux (ou WSL no Windows), g++ com C++20 e make. Python 3 com matplotlib só para os scripts de medição.

    make deps     # instala as dependências (Ubuntu/Debian, usa sudo)
    make          # compila os programas para bin/
    make clean    # remove a pasta bin/

Os programas correm a partir desta pasta, como `bin/nome`, e todos mostram a ajuda com `-h`. Aceitam PGM, PPM e
RAW. Num RAW é preciso dar `-rows R -cols C` e, em 16 bits, `-bpp 16` (a ordem dos bytes é `-be` por omissão, ou
`-le`). Os descodificadores leem tudo do cabeçalho do ficheiro comprimido.

## Parte I

    bin/img_hist [-bits lo-hi] [-o h.svg] img         # entropia dos valores e das diferenças, histograma em SVG
    bin/img_quant -b bits img saida                    # quantização uniforme para 'bits' bits por amostra
    bin/img_cmp original outra                         # erro máximo e PSNR (por canal e 'all')

## Parte II (sem perdas)

    bin/img_lossless_enc [-p N] [-c 0|1] [-noctx] [-v] img comprimido
    bin/img_lossless_dec comprimido saida

`-p N` fixa o preditor (0 = MED; por omissão testa os 8 e guarda o melhor), `-c 0` usa RGB em vez de YCoCg-R,
`-noctx` tira as classes de atividade, `-v` mostra o tamanho, os bpp e o tempo.

## Parte III (com perdas)

    bin/img_lossy_enc [-q 1..100] [-v] img comprimido    # -q maior dá mais qualidade (75 por omissão)
    bin/img_lossy_dec comprimido saida

## Exemplos

    bin/img_lossless_enc -v lena.ppm lena.icl && bin/img_lossless_dec lena.icl r.ppm && cmp lena.ppm r.ppm
    bin/img_lossy_enc -v -q 50 lena.ppm lena.icy && bin/img_lossy_dec lena.icy l.ppm && bin/img_cmp lena.ppm l.ppm
    bin/img_lossy_enc -v -q 90 -rows 1124 -cols 1124 -bpp 16 jkt.raw jkt.icy

## Medições

Depois de `make`; precisam de
`sudo apt install libjpeg-turbo-progs libopenjp2-tools libjxl-tools ffmpeg zstd xz-utils time`:

    python3 scripts/bench_lossless.py imagens... > resultados.csv                    # Parte II
    scripts/bench_lossy.sh imagens... > resultados/benchmark-lossy.csv              # Parte III
    python3 scripts/compara_lossy.py resultados/benchmark-lossy.csv                  # tabelas da Parte III
    python3 scripts/grafico_lossy.py resultados/benchmark-lossy.csv resultados/graficos

Os relatórios estão em `docs/`.
