#!/usr/bin/env python3
"""confere_opencv.py — compara a nossa saída com a da OpenCV de verdade.

Responsável: João Pedro Tomaz

Precisa de: pip install --user opencv-contrib-python-headless numpy
Uso: python3 tests/confere_opencv.py entrada.ppm nossa_saida.ppm <alpha> <K> <niters>
Sai com código 0 se a diferença máxima for 0 (imagens iguais), 1 se não.
"""
import sys

import cv2
import numpy as np

if len(sys.argv) != 6:
    sys.exit(__doc__)
entrada, nossa = sys.argv[1], sys.argv[2]
alpha, K, n = float(sys.argv[3]), float(sys.argv[4]), int(sys.argv[5])

img = cv2.imread(entrada)
if img is None:
    sys.exit("erro: não foi possível ler %s" % entrada)
nos = cv2.imread(nossa)
if nos is None:
    sys.exit("erro: não foi possível ler %s" % nossa)

# Contorno para o bug da OpenCV 5.1.0 (anisodiff.cpp:282, item A1 em docs/REVISOES.md):
# com niters >= 2, copyMakeBorder usa ROI sem BORDER_ISOLATED e lê lixo na borda.
# Chamando 1 iteração por vez (n vezes), a borda é replicada corretamente em cada passo.
ref = img
for _ in range(n):
    ref = cv2.ximgproc.anisotropicDiffusion(ref, alpha, K, 1)
if ref.shape != nos.shape:
    sys.exit("erro: dimensões diferentes (OpenCV %s vs nossa %s)"
             % (ref.shape, nos.shape))

d = np.abs(ref.astype(int) - nos.astype(int))
dif = int((d.sum(axis=2) > 0).sum())
print("diferença máxima: %d | pixels diferentes: %d de %d"
      % (d.max(), dif, d.shape[0] * d.shape[1]))
sys.exit(0 if d.max() == 0 else 1)
