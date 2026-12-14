#
# grafico_lossy.py -- Parte III, item 7: curvas taxa-distorcao (bpp x PSNR) dos 4 codecs, uma figura por imagem
#
# usar (na pasta IC_proj2):
#   python3 scripts/grafico_lossy.py resultados/benchmark-lossy.csv resultados/graficos
#
# cada curva liga os pontos (bpp, PSNR) de um codec; quanto mais acima, melhor (mais PSNR com os mesmos bits)
# os pontos com PSNR infinita (sem perdas) ficam de fora
#

import csv
import os
import sys
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")  # so gravar ficheiros, sem janela
import matplotlib.pyplot as plt

NOMES = {"nosso": "nosso codec", "jpeg": "JPEG", "j2k": "JPEG 2000", "jxl": "JPEG-XL"}
ESTILO = {"nosso": "o-", "jpeg": "s--", "j2k": "^--", "jxl": "d--"}

if len(sys.argv) != 3:
    print("usar: python3 scripts/grafico_lossy.py resultados/benchmark-lossy.csv pasta_saida")
    sys.exit(1)

curvas = defaultdict(lambda: defaultdict(list))
for l in csv.DictReader(open(sys.argv[1])):
    if l["psnr_db"] != "inf":
        curvas[l["imagem"]][l["codec"]].append((float(l["bpp"]), float(l["psnr_db"])))

os.makedirs(sys.argv[2], exist_ok=True)
for img, cs in curvas.items():
    plt.figure(figsize=(6, 4))
    for codec in ("nosso", "jpeg", "j2k", "jxl"):
        pontos = sorted(cs.get(codec, []))
        pontos = [p for p in pontos if p[0] <= 4.5]  # ate 4.5 bpp: e onde os codecs se distinguem
        if pontos:
            plt.plot([b for b, _ in pontos], [p for _, p in pontos], ESTILO[codec], label=NOMES[codec], markersize=4)
    plt.xlabel("bits por pixel (bpp)")
    plt.ylabel("PSNR (dB)")
    plt.title(img)
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(sys.argv[2], img.replace(".", "_") + ".png"), dpi=120)
    plt.close()
print(len(curvas), "figuras em", sys.argv[2])
