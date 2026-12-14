#
# compara_lossy.py -- Parte III, item 7: le o CSV do bench_lossy.sh e compara os codecs com o MESMO bpp
#
# usar (na pasta IC_proj2):
#   python3 scripts/compara_lossy.py resultados/benchmark-lossy.csv
#
# 1) para cada imagem: PSNR do nosso codec e diferenca de cada codec da familia JPEG (positivo = melhor que o nosso),
#    em alguns valores de bpp, por interpolacao linear entre os pontos vizinhos da curva (como o compara_rd.py)
# 2) media dessas diferencas por tipo de imagem (PPM / PGM)
# 3) tempo e memoria medios de cada codec
#
# os pontos com PSNR infinita (sem perdas) ficam de fora da curva
#

import csv
import sys
from collections import defaultdict

BPPS = (0.25, 0.5, 1.0, 2.0, 4.0)
OUTROS = ("jpeg", "j2k", "jxl")


def psnr_em(pontos, bpp):
    for (b0, p0), (b1, p1) in zip(pontos, pontos[1:]):
        if b0 <= bpp <= b1:
            return p0 + (p1 - p0) * (bpp - b0) / (b1 - b0)
    return None  # bpp fora da curva


if len(sys.argv) != 2:
    print("usar: python3 scripts/compara_lossy.py resultados/benchmark-lossy.csv")
    sys.exit(1)

linhas = list(csv.DictReader(open(sys.argv[1])))

# curvas[imagem][codec] = [(bpp, psnr), ...] ordenados por bpp
curvas = defaultdict(lambda: defaultdict(list))
for l in linhas:
    if l["psnr_db"] != "inf":
        curvas[l["imagem"]][l["codec"]].append((float(l["bpp"]), float(l["psnr_db"])))

# 1) cada imagem
difs = defaultdict(list)  # difs[(tipo, codec, bpp)] = [diferencas]
for img in curvas:
    c = {codec: sorted(p) for codec, p in curvas[img].items()}
    tipo = img.split(".")[-1]
    print(img)
    print(f"  {'bpp':>5} {'nosso':>8}" + "".join(f" {o:>8}" for o in OUTROS))
    for bpp in BPPS:
        nosso = psnr_em(c["nosso"], bpp)
        if nosso is None:
            continue
        texto = f"  {bpp:5.2f} {nosso:8.2f}"
        for o in OUTROS:
            p = psnr_em(c.get(o, []), bpp)
            if p is None:
                texto += f" {'-':>8}"
            else:
                texto += f" {p - nosso:+8.2f}"
                difs[(tipo, o, bpp)].append(p - nosso)
        print(texto)
    print()

# 2) medias
print("media da diferenca para o nosso codec (dB, com o mesmo bpp; entre parenteses o numero de imagens)")
for tipo in ("ppm", "pgm"):
    print(f"  {tipo}")
    for bpp in BPPS:
        texto = f"  {bpp:5.2f}"
        for o in OUTROS:
            d = difs.get((tipo, o, bpp), [])
            texto += f"  {o} {sum(d) / len(d):+6.2f} ({len(d):2d})" if d else f"  {o} {'-':>6} (  )"
        print(texto)
print()

# 3) tempo e memoria
print("tempo medio (s) e memoria maxima media (MiB) por execucao")
for tipo in ("ppm", "pgm"):
    print(f"  {tipo}")
    for codec in ("nosso",) + OUTROS:
        ls = [l for l in linhas if l["codec"] == codec and l["imagem"].endswith(tipo)]
        if not ls:
            continue
        media = lambda campo: sum(float(l[campo]) for l in ls) / len(ls)
        print(f"  {codec:>6}  codificar {media('enc_s'):5.2f} s {media('enc_kib') / 1024:6.1f} MiB"
              f"   descodificar {media('dec_s'):5.2f} s {media('dec_kib') / 1024:6.1f} MiB")
