#
# Compara duas versoes do codec com o MESMO bpp (a comparacao justa numa curva taxa-distorcao)
#
# usar (no terminal Linux/WSL, na pasta IC_proj2, depois de um exp_*.sh ter compilado as versoes):
#   python3 tests/parte3/escolha/compara_rd.py bin/cor0 bin/cor1 imgs-ppm/lena.ppm imgs-ppm/peppers.ppm
#
# para cada versao corre tabela_q.sh com -q = 5, 10, ..., 95 (pontos bpp, PSNR da curva) e depois,
# para alguns valores de bpp, calcula a PSNR de cada versao por interpolacao linear entre os pontos vizinhos
#

import os
import subprocess
import sys

QS = " ".join(str(q) for q in range(5, 100, 5))
TABELA = os.path.join(os.path.dirname(__file__), "tabela_q.sh")


def curva(pasta_bin, img):
    env = dict(os.environ, BIN=pasta_bin, QS=QS)
    out = subprocess.run(["bash", TABELA, img], env=env, capture_output=True, text=True).stdout
    pontos = []
    for linha in out.splitlines():
        f = linha.split()
        if len(f) == 4 and f[0].isdigit():
            pontos.append((float(f[2]), float(f[3])))  # (bpp, PSNR)
    return sorted(pontos)


def psnr_em(pontos, bpp):
    for (b0, p0), (b1, p1) in zip(pontos, pontos[1:]):
        if b0 <= bpp <= b1:
            return p0 + (p1 - p0) * (bpp - b0) / (b1 - b0)
    return None  # bpp fora da curva


if len(sys.argv) < 4:
    print(__doc__ or "usar: python3 compara_rd.py binA binB imagem...")
    sys.exit(1)

a, b = sys.argv[1], sys.argv[2]
for img in sys.argv[3:]:
    ca, cb = curva(a, img), curva(b, img)
    print(img)
    print(f"  {'bpp':>5} {'PSNR ' + a:>16} {'PSNR ' + b:>16} {'ganho de B':>12}")
    for bpp in (0.25, 0.5, 1.0, 2.0, 4.0, 8.0):
        pa, pb = psnr_em(ca, bpp), psnr_em(cb, bpp)
        if pa is not None and pb is not None:
            print(f"  {bpp:5.2f} {pa:16.2f} {pb:16.2f} {pb - pa:+9.2f} dB")
    print()
