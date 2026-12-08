#!/usr/bin/env python3
"""plot.py — gráficos T x n (tempo x tamanho da imagem) e tabela de desempenho.

Responsável: José Neto

Lê results/bench.csv (gerado por bench/run_bench.sh), usa a MEDIANA das
repetições e gera:
  results/tempo_x_n.png        tempo de OpenMP e CUDA conforme o tamanho (serial de referência)
  results/speedup.png          quantas vezes a CUDA é mais rápida que a OpenMP, por tamanho
  results/openmp_threads.png   OpenMP com cada número de threads (só se houver mais de um)
  results/desempenho.md        tabela para colar no docs/TESTES.md
Barras de erro: da menor à maior medição entre as repetições.
Se a OpenMP foi medida com mais de um número de threads, os dois primeiros
gráficos usam, em cada tamanho, a configuração mais rápida.
Uso (na raiz do repositório): python3 bench/plot.py
"""
import csv
import math
import statistics
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")                       # gera PNG sem abrir janela
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter, NullLocator

# Cores: tinta para texto, cinza para a referência, uma cor por versão.
TINTA, TINTA2, APAGADO = "#0b0b0b", "#52514e", "#898781"
GRADE, EIXO, FUNDO, FAIXA = "#e1e0d9", "#c3c2b7", "#fcfcfb", "#f0efec"
AZUL, LARANJA = "#2a78d6", "#eb6834"         # OpenMP, CUDA
AZUL_CLARO, AZUL_ESCURO = "#6da7ec", "#104281"
plt.rcParams.update({
    "font.size": 12, "figure.facecolor": FUNDO, "axes.facecolor": FUNDO,
    "savefig.facecolor": FUNDO, "axes.edgecolor": EIXO, "axes.labelcolor": TINTA2,
    "text.color": TINTA, "xtick.color": TINTA2, "ytick.color": TINTA2,
    "axes.spines.top": False, "axes.spines.right": False,
    "grid.color": GRADE, "grid.linewidth": 0.8, "axes.axisbelow": True,
})

ORDEM = {"serial": 0, "omp": 1, "cuda": 2}

tempos = defaultdict(list)                   # ((versao, threads), lado) -> [tempos]
with open("results/bench.csv") as f:
    for r in csv.DictReader(f):
        tempos[((r["versao"], r["threads"]), int(r["largura"]))].append(float(r["tempo_s"]))

med = {chave: statistics.median(v) for chave, v in tempos.items()}
tmin = {chave: min(v) for chave, v in tempos.items()}
tmax = {chave: max(v) for chave, v in tempos.items()}
# desvio padrão das repetições, em % da mediana (0 se só houver 1 repetição)
dpr = {chave: (100 * statistics.stdev(v) / med[chave] if len(v) > 1 else 0.0)
       for chave, v in tempos.items()}
series = sorted({k[0] for k in med},
                key=lambda s: (ORDEM[s[0]], int(s[1]) if s[1].isdigit() else 0))
lados = sorted({k[1] for k in med})
SERIAL, CUDA = ("serial", "1"), ("cuda", "-")
series_omp = [s for s in series if s[0] == "omp"]
tem_cuda = any(s == CUDA for s in series)

nomes = {}
for s in series:
    nomes[s] = {"serial": "Serial", "cuda": "CUDA"}.get(s[0], "OpenMP (%s threads)" % s[1])


def br(v, casas=1):                          # número com vírgula decimal
    return ("%.*f" % (casas, v)).replace(".", ",")


def vezes(v):                                # "24,7×", "195×"
    return br(v, 0 if v >= 100 else 1) + "×"


def rotulo_tempo(t, _=None):                 # 0.001 -> "1 ms", 10 -> "10 s"
    return ("%g ms" % (t * 1000) if t < 1 else "%g s" % t).replace(".", ",")


def melhor_omp(n):                           # configuração OpenMP mais rápida em N x N
    cand = [s for s in series_omp if (s, n) in med]
    return min(cand, key=lambda s: med[(s, n)]) if cand else None


def linha(ax, xs, chaves, cor, rotulo, **kw):
    """Curva da mediana com barra de erro (mín. e máx. das repetições)."""
    ys = [med[c] for c in chaves]
    erro = [[med[c] - tmin[c] for c in chaves], [tmax[c] - med[c] for c in chaves]]
    kw.setdefault("linestyle", "-")
    ax.errorbar(xs, ys, yerr=erro, fmt="o", color=cor, label=rotulo, markersize=7,
                capsize=4, elinewidth=1.3, **kw)
    return ys


def eixos_tempo(ax, ns):
    px = [n * n for n in ns]
    ax.set_xscale("log"); ax.set_yscale("log")
    ax.set_xticks(px); ax.set_xticklabels(["%d²" % n for n in ns])
    ax.xaxis.set_minor_locator(NullLocator()); ax.yaxis.set_minor_locator(NullLocator())
    ax.yaxis.set_major_formatter(FuncFormatter(rotulo_tempo))
    ax.grid(True, axis="y")
    ax.set_xlabel("tamanho da imagem (N × N pixels)")
    ax.set_ylabel("tempo do filtro")
    ax.set_xlim(px[0] / 1.6, px[-1] * 7)     # espaço à direita para o nome das curvas


def titulo(fig, texto, sub):
    fig.text(0.015, 0.965, texto, fontsize=16, fontweight="bold", va="top")
    fig.text(0.015, 0.905, sub, fontsize=11, color=TINTA2, va="top")


omp_de = {n: melhor_omp(n) for n in lados}
ns = [n for n in lados if omp_de[n] and (not tem_cuda or (CUDA, n) in med)]
px = [n * n for n in ns]
nome_omp = ("OpenMP" if len(series_omp) > 1 else nomes[series_omp[0]]) if series_omp else ""

# ---- Gráfico 1: tempo x n ---------------------------------------------------
fig, ax = plt.subplots(figsize=(11, 6.2))
fig.subplots_adjust(top=0.82, left=0.09, right=0.98, bottom=0.11)
eixos_tempo(ax, ns)
if all((SERIAL, n) in med for n in ns):
    ys = linha(ax, px, [(SERIAL, n) for n in ns], APAGADO, "Serial (referência)",
               linewidth=1.4, linestyle="--")
    ax.text(px[-1] * 1.35, ys[-1], "Serial", va="center", color=TINTA2)
y_omp = linha(ax, px, [(omp_de[n], n) for n in ns], AZUL, nome_omp, linewidth=2.4)
ax.text(px[-1] * 1.35, y_omp[-1], nome_omp, va="center", fontweight="bold")
if tem_cuda:
    y_cuda = linha(ax, px, [(CUDA, n) for n in ns], LARANJA, "CUDA", linewidth=2.4)
    ax.text(px[-1] * 1.35, y_cuda[-1], "CUDA (GPU)", va="center", fontweight="bold")
    topo = max(max(y_omp), max(y_cuda), med.get((SERIAL, ns[-1]), 0)) * 6
    ax.set_ylim(top=topo)
    # a partir de qual tamanho a CUDA ganha sempre
    i = next((k for k in range(len(ns))
              if all(y_cuda[j] < y_omp[j] for j in range(k, len(ns)))), None)
    if i is not None and i > 0:
        corte = math.sqrt(px[i - 1] * px[i])
        ax.axvspan(ax.get_xlim()[0], corte, color=FAIXA, zorder=0)
        ax.axvline(corte, color=EIXO, linewidth=1, zorder=0)
        tr = ax.get_xaxis_transform()
        ax.text(corte / 1.15, 0.965, "OpenMP mais rápido", transform=tr, ha="right",
                va="top", color=TINTA2, fontsize=12)
        ax.text(corte * 1.15, 0.965, "CUDA mais rápida", transform=tr, ha="left",
                va="top", color=TINTA2, fontsize=12)
    # distância entre as duas curvas no maior tamanho
    ax.annotate("", xy=(px[-1], y_cuda[-1] * 1.25), xytext=(px[-1], y_omp[-1] / 1.25),
                arrowprops=dict(arrowstyle="<->", color=TINTA, linewidth=1.4))
    ax.text(px[-1] / 1.35, math.sqrt(y_cuda[-1] * y_omp[-1]) / 2,
            "%s\nmais rápida" % vezes(y_omp[-1] / y_cuda[-1]),
            ha="right", va="center", fontsize=14, fontweight="bold")
ax.legend(loc="lower right", frameon=False, bbox_to_anchor=(0.86, 0.02))
sub = "Ponto = mediana das repetições · barra = menor e maior medição · eixos em escala log"
if len(series_omp) > 1:
    sub += "\nOpenMP: em cada tamanho, a mais rápida entre %s threads" % " e ".join(
        s[1] for s in series_omp)
titulo(fig, "Tempo × tamanho da imagem: OpenMP × CUDA", sub)
fig.savefig("results/tempo_x_n.png", dpi=160)
plt.close(fig)

# ---- Gráfico 2: quantas vezes a CUDA é mais rápida que a OpenMP -------------
if tem_cuda:
    fig, ax = plt.subplots(figsize=(11, 6.2))
    fig.subplots_adjust(top=0.82, left=0.09, right=0.98, bottom=0.11)
    ax.set_yscale("log")
    for k, n in enumerate(ns):
        o, c = (omp_de[n], n), (CUDA, n)
        r = med[o] / med[c]
        pior, melhor = tmin[o] / tmax[c], tmax[o] / tmin[c]
        cor = LARANJA if r >= 1 else AZUL    # a cor é de quem ganhou
        ax.bar(k, abs(r - 1), bottom=min(r, 1), width=0.62, color=cor)
        ax.errorbar(k, r, yerr=[[r - pior], [melhor - r]], fmt="none", ecolor=TINTA2,
                    capsize=5, elinewidth=1.3)
        if r >= 1:
            ax.text(k, melhor * 1.12, vezes(r), ha="center", va="bottom",
                    fontsize=14, fontweight="bold")
        else:
            ax.text(k, pior / 1.12, vezes(1 / r), ha="center", va="top",
                    fontsize=14, fontweight="bold")
    ax.axhline(1, color=TINTA2, linewidth=1.2)
    ax.text(0.02, 0.97, "acima de 1×: CUDA mais rápida", transform=ax.transAxes,
            va="top", color=TINTA2)
    ax.text(0.98, 0.03, "abaixo de 1×: OpenMP mais rápido", transform=ax.transAxes,
            va="bottom", ha="right", color=TINTA2)
    ax.set_xticks(range(len(ns))); ax.set_xticklabels(["%d²" % n for n in ns])
    marcas = [0.1, 0.2, 0.5, 1, 2, 5, 10, 20, 50]
    ax.set_yticks(marcas); ax.set_yticklabels([("%g×" % m).replace(".", ",") for m in marcas])
    ax.yaxis.set_minor_locator(NullLocator())
    ax.set_ylim(0.1, 80); ax.set_xlim(-0.6, len(ns) - 0.4)
    ax.grid(True, axis="y")
    ax.set_xlabel("tamanho da imagem (N × N pixels)")
    ax.set_ylabel("T OpenMP / T CUDA")
    titulo(fig, "Quantas vezes a CUDA é mais rápida que o OpenMP",
           "Razão entre as medianas · barra de erro = pior e melhor caso entre as repetições"
           " · eixo em escala log")
    fig.savefig("results/speedup.png", dpi=160)
    plt.close(fig)

# ---- Gráfico 3: OpenMP com cada número de threads ---------------------------
if len(series_omp) > 1:
    fig, ax = plt.subplots(figsize=(11, 6.2))
    fig.subplots_adjust(top=0.82, left=0.09, right=0.98, bottom=0.11)
    eixos_tempo(ax, lados)
    pxl = [n * n for n in lados]
    if all((SERIAL, n) in med for n in lados):
        ys = linha(ax, pxl, [(SERIAL, n) for n in lados], APAGADO, "Serial (referência)",
                   linewidth=1.4, linestyle="--")
        ax.text(pxl[-1] * 1.35, ys[-1], "Serial", va="center", color=TINTA2)
    tons = [AZUL_CLARO, AZUL_ESCURO, AZUL, "#184f95"]
    fins = []
    for k, s in enumerate(series_omp):
        xs = [n for n in lados if (s, n) in med]
        ys = linha(ax, [n * n for n in xs], [(s, n) for n in xs], tons[k % len(tons)],
                   nomes[s], linewidth=2.4)
        fins.append((ys[-1], "%s threads" % s[1]))
    fins.sort()                              # afasta os nomes se as curvas terminam juntas
    for k, (y, nome) in enumerate(fins):
        if k and y < fins[k - 1][0] * 1.9:
            y = fins[k - 1][0] * 1.9
            fins[k] = (y, nome)
        ax.text(pxl[-1] * 1.35, y, nome, va="center", fontweight="bold")
    ax.legend(loc="lower right", frameon=False, bbox_to_anchor=(0.86, 0.02))
    titulo(fig, "OpenMP: %s threads" % " × ".join(s[1] for s in series_omp),
           "Ponto = mediana das repetições · barra = menor e maior medição · eixos em escala log")
    fig.savefig("results/openmp_threads.png", dpi=160)
    plt.close(fig)

# ---- Tabela -----------------------------------------------------------------
outras = [s for s in series if s != SERIAL]
with open("results/desempenho.md", "w", encoding="utf-8") as f:
    f.write("| imagem | n (pixels) | " + " | ".join(nomes[s] + " (s)" for s in series)
            + " | " + " | ".join("S " + nomes[s] for s in outras) + " |\n")
    f.write("|---" * (2 + len(series) + len(outras)) + "|\n")
    for n in lados:
        cel = ["%.6f" % med[(s, n)] if (s, n) in med else "—" for s in series]
        sp = ["%.2f" % (med[(SERIAL, n)] / med[(s, n)])
              if (s, n) in med and (SERIAL, n) in med else "—" for s in outras]
        f.write("| %dx%d | %d | %s | %s |\n" % (n, n, n * n, " | ".join(cel), " | ".join(sp)))

    # Variação entre as repetições: mín. – máx. (s) e desvio padrão em % da mediana
    f.write("\nVariação entre as repetições: mín. – máx. em segundos (desvio padrão em % da mediana)\n\n")
    f.write("| imagem | " + " | ".join(nomes[s] for s in series) + " |\n")
    f.write("|---" * (1 + len(series)) + "|\n")
    for n in lados:
        cel = ["%.6f – %.6f (%.1f%%)" % (tmin[(s, n)], tmax[(s, n)], dpr[(s, n)])
               if (s, n) in med else "—" for s in series]
        f.write("| %dx%d | %s |\n" % (n, n, " | ".join(cel)))
print(open("results/desempenho.md", encoding="utf-8").read())
print("Gráficos em results/: tempo_x_n.png, speedup.png"
      + (", openmp_threads.png" if len(series_omp) > 1 else ""))
