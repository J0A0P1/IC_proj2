# curvas taxa-distorcao do relatorio e medias com o mesmo bpp (positivo = melhor que o nosso)
# correr nesta pasta: python figura_rd.py ../../../resultados/benchmark-lossy.csv jpeg-444.csv ../figuras/rd.pdf
import csv, sys
from collections import defaultdict
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
c = defaultdict(lambda: defaultdict(list))
for f in sys.argv[1:3]:
    for l in csv.DictReader(open(f)):
        if l["psnr_db"] != "inf":
            c[l["imagem"]][l["codec"]].append((float(l["bpp"]), float(l["psnr_db"])))
def em(p, b):
    p = sorted(p)
    for (x, y), (u, v) in zip(p, p[1:]):
        if x <= b <= u:
            return y + (v - y) * (b - x) / (u - x)
for tipo in ("ppm", "pgm"):
    for o in ("jpeg", "jpeg444", "j2k", "jxl"):
        t = f"{tipo} {o:8}"
        for b in (0.5, 1, 2, 4):
            d = [em(x[o], b) - em(x["nosso"], b) for i, x in c.items()
                 if i.endswith(tipo) and em(x[o], b) is not None and em(x["nosso"], b) is not None]
            t += f"  {b}: {sum(d)/len(d):+.2f} ({len(d)})" if d else f"  {b}: -"
        print(t)
E1 = {"nosso": ("nosso", "o-", "C0"), "jpeg": ("JPEG (4:2:0)", "s--", "C1"), "jpeg444": ("JPEG 4:4:4", "v:", "C4"),
      "j2k": ("JPEG 2000", "^--", "C2"), "jxl": ("JPEG-XL", "d--", "C3")}
fig, ax = plt.subplots(1, 3, figsize=(11, 3.4))
for a, img in zip(ax, ("lena.ppm", "airplane.ppm", "barbara.pgm")):
    for k, (n, e, cor) in E1.items():
        if k == "jpeg444" and img.endswith("pgm"):
            continue
        p = [q for q in sorted(c[img][k]) if q[0] <= 4.2]
        a.plot(*zip(*p), e, color=cor, label=n, markersize=3.5, linewidth=1.3)
    a.set_title(img, fontsize=10); a.set_xlabel("bits por pixel (bpp)"); a.grid(alpha=0.3)
ax[0].set_ylabel("PSNR (dB)"); ax[0].legend(fontsize=8)
plt.tight_layout(); plt.savefig(sys.argv[3])
