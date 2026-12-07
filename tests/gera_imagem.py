#!/usr/bin/env python3
"""gera_imagem.py — gera uma imagem PPM (P6) de teste, sem precisar de foto.

Responsável: João Pedro Tomaz

A imagem tem degradê, um xadrez (bordas fortes) e ruído: assim o filtro tem
ruído para tirar e bordas para preservar. A mesma semente gera sempre a
mesma imagem, então todo mundo testa com os mesmos dados.

Uso: python3 tests/gera_imagem.py <largura> <altura> <saida.ppm> [semente]
"""
import sys

import numpy as np


def gera(largura, altura, semente=1):
    rng = np.random.default_rng(semente)
    y, x = np.mgrid[0:altura, 0:largura]
    r = x * 255 // max(largura - 1, 1)              # degradê horizontal
    g = y * 255 // max(altura - 1, 1)               # degradê vertical
    b = ((x // 16 + y // 16) % 2) * 200             # xadrez 16 x 16
    img = np.stack([r, g, b], axis=2).astype(np.float64)
    img += rng.normal(0, 25, img.shape)             # ruído
    return np.clip(img, 0, 255).astype(np.uint8)


def grava_ppm(caminho, img):
    altura, largura, _ = img.shape
    with open(caminho, "wb") as f:
        f.write(b"P6\n%d %d\n255\n" % (largura, altura))
        f.write(img.tobytes())


if __name__ == "__main__":
    if len(sys.argv) not in (4, 5):
        sys.exit(__doc__)
    w, h = int(sys.argv[1]), int(sys.argv[2])
    semente = int(sys.argv[4]) if len(sys.argv) == 5 else 1
    grava_ppm(sys.argv[3], gera(w, h, semente))
