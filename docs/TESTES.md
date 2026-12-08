# Testes e desempenho

**Responsáveis:** João Pedro Tomaz (corretude) e José Neto (desempenho)

## Ambiente
- Corretude rodada em: Intel Core i5-1145G7 @ 2.60GHz (4 núcleos físicos, 8 threads), CachyOS Linux (Kernel 7.3.6-1-cachyos) — CPU + OpenCV 5.1.0; e Google Colab com GPU NVIDIA Tesla T4 (Ubuntu 24.04) — bateria completa (CPU + OpenCV 5.1.0 + CUDA)
- gcc: `gcc (GCC) 16.2.1 20261122` (local) / `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0` (Colab)
- nvcc: `Build cuda_13.0.r13.0/compiler.36424714_0` (Colab)

## 1. Corretude (João Pedro Tomaz)

Critério: OpenMP e CUDA geram a **mesma imagem** da serial, byte a byte (`cmp`),
e a serial bate com a OpenCV 5.1.0 (`tests/confere_opencv.py`).

Como rodar: `bash tests/run_tests.sh`

| O que foi testado | Casos | Passaram |
|---|---|---|
| Serial roda | 32 | 32 |
| Serial = entrada com 0 iterações | 8 | 8 |
| Serial = OpenCV | 24 | 24 |
| OpenMP = serial (1, 2 e 4 threads) | 96 | 96 |
| CUDA = serial | 32 | 32 |
| Recusa entradas erradas | 27 | 27 |
| **Total** | **219** | **219** |

Tabela completa: `results/tests.csv`.

Observações:
- **Bug na OpenCV 5.1.0 original (item A1 de `docs/REVISOES.md`):** na primeira execução com OpenCV 5.1.0 real, 21 de 24 casos de `serial_x_opencv` falharam nas bordas quando `niters >= 2`. Conforme apontado pelo Augusto na revisão (`anisodiff.cpp:282`), a OpenCV chama `copyMakeBorder` sobre uma ROI sem `BORDER_ISOLATED` a partir da 2ª iteração, lendo lixo na margem e tornando-se não determinística. Contornado em `tests/confere_opencv.py` chamando a OpenCV `n` vezes com `niters = 1` (replicando a borda corretamente a cada passo); após o ajuste, **24 de 24** casos bateram byte a byte com a nossa serial.
- **Bateria completa validada (219 de 219 passaram, 0 falhas):** Serial, OpenMP (1, 2 e 4 threads), OpenCV 5.1.0 e CUDA (GPU T4 no Google Colab) produziram saída idêntica byte a byte (`cmp`) em todos os tamanhos e parâmetros testados, e as 3 versões recusaram corretamente todas as 27 entradas inválidas (9 por versão).

## 2. Desempenho (José Neto)

Medido em 08/12/2026, as três versões na mesma máquina (`results/maquina.txt`):
AMD Ryzen 7 5700X3D (8 núcleos físicos, 16 threads), NVIDIA GeForce RTX 5070 (12 GB),
Ubuntu 24.04 no WSL 2, gcc 13.3.0, nvcc 12.9.86.

Imagens N x N de 32 a 4096, 10 iterações, alpha = 0,1, K = 0,02.
Mediana de 5 repetições. Tempo da CUDA inclui as cópias CPU <-> GPU.
A OpenMP foi medida com 8 threads (núcleos físicos) e com 16 (todos os núcleos lógicos).
A tarefa pedia de 256 a 4096; os tamanhos 32, 64 e 128 entraram para o gráfico mostrar
o ponto em que as curvas se cruzam.

Como rodar:
`TAMANHOS="32 64 128 256 512 1024 2048 4096" THREADS="8 16" bash bench/run_bench.sh && python3 bench/plot.py`

| imagem | n (pixels) | Serial (s) | OpenMP 8 th (s) | OpenMP 16 th (s) | CUDA (s) | S OpenMP 8 th | S OpenMP 16 th | S CUDA |
|---|---|---|---|---|---|---|---|---|
| 32x32 | 1024 | 0.000333 | 0.000686 | 0.079461 | 0.002295 | 0.49 | 0.00 | 0.15 |
| 64x64 | 4096 | 0.001332 | 0.001186 | 0.079521 | 0.002077 | 1.12 | 0.02 | 0.64 |
| 128x128 | 16384 | 0.005310 | 0.001741 | 0.078936 | 0.002341 | 3.05 | 0.07 | 2.27 |
| 256x256 | 65536 | 0.021362 | 0.005157 | 0.079498 | 0.002141 | 4.14 | 0.27 | 9.98 |
| 512x512 | 262144 | 0.088796 | 0.019043 | 0.079734 | 0.002405 | 4.66 | 1.11 | 36.92 |
| 1024x1024 | 1048576 | 0.372364 | 0.077694 | 0.082870 | 0.003801 | 4.79 | 4.49 | 97.96 |
| 2048x2048 | 4194304 | 1.491098 | 0.297751 | 0.215884 | 0.009237 | 5.01 | 6.91 | 161.43 |
| 4096x4096 | 16777216 | 6.222404 | 1.073523 | 0.789905 | 0.031982 | 5.80 | 7.88 | 194.56 |

S = T_serial / T. Medições brutas: `results/bench.csv`. Tabela: `results/desempenho.md`.
Divisão do tempo da CUDA (kernels e cópias, por repetição): `results/cuda_detalhe.csv`.

**Gráfico T x n (OpenMP x CUDA).** A curva da OpenMP usa, em cada tamanho, a mais rápida
entre 8 e 16 threads; a serial aparece tracejada, só como referência. A faixa cinza marca
os tamanhos em que a OpenMP ganha.

![Tempo x n](../results/tempo_x_n.png)

**Quantas vezes a CUDA é mais rápida que a OpenMP** (T OpenMP / T CUDA, mesma OpenMP do
gráfico acima). Barra para cima: a CUDA ganha; para baixo: a OpenMP ganha.

![CUDA x OpenMP](../results/speedup.png)

**OpenMP com 8 e com 16 threads**, que é de onde sai a escolha "8 threads até 1024x1024,
16 daí para cima".

![OpenMP 8 x 16 threads](../results/openmp_threads.png)

**Barras de erro (5 repetições).** Nos gráficos de tempo o ponto é a mediana e a barra vai
da menor à maior das 5 medições. No gráfico de razão a barra é o pior e o melhor caso
(OpenMP mais rápida / CUDA mais lenta até OpenMP mais lenta / CUDA mais rápida). A tabela
abaixo dá o desvio padrão das 5 repetições em % da mediana; mínimo e máximo de cada ponto
estão em `results/desempenho.md`.

| imagem | Serial | OpenMP 8 th | OpenMP 16 th | CUDA |
|---|---|---|---|---|
| 32x32 | 6,8% | 28,7% | 43,6% | 6,8% |
| 64x64 | 16,5% | 256,7% | 5,2% | 8,1% |
| 128x128 | 1,9% | 12,1% | 19,9% | 6,2% |
| 256x256 | 18,7% | 19,1% | 0,8% | 2,7% |
| 512x512 | 1,3% | 13,1% | 3,9% | 2,6% |
| 1024x1024 | 4,0% | 5,9% | 17,6% | 3,1% |
| 2048x2048 | 2,7% | 16,9% | 6,7% | 6,5% |
| 4096x4096 | 4,6% | 2,8% | 3,7% | 5,7% |

A CUDA é a mais estável (2,6% a 8,1%). A OpenMP é a que mais varia, principalmente em
imagem pequena: em 64x64 com 8 threads uma das 5 repetições levou 7,9 ms contra ~1 ms das
outras (por isso 256,7%), e em 32x32 com 16 threads uma repetição levou 2,2 ms contra
~80 ms das outras. É por causa dessas medições isoladas que o ponto do gráfico é a mediana
e não a média. Nas imagens grandes (4096x4096) todas as versões variam menos de 6%, então
as diferenças entre as curvas são muito maiores que as barras.

## 3. Análise (José Neto)

- **Imagens pequenas:** a GPU perde. Em 32x32 a serial é a mais rápida (0,33 ms) e a CUDA
  leva 2,3 ms, cerca de 7 vezes mais. O tempo da CUDA fica parado em ~2 ms de 32x32 até
  512x512: é custo fixo (lançar os kernels e fazer as cópias), não é conta. A CUDA passa a
  serial entre 64x64 e 128x128 e passa a OpenMP (8 threads) entre 128x128 e 256x256.
- **Imagens grandes:** a CUDA dispara. Em 4096x4096 ela leva 0,032 s contra 0,790 s da
  melhor OpenMP (16 threads): **24,7 vezes mais rápida que a OpenMP** e 194,6 vezes mais
  rápida que a serial. Em 2048x2048 são 23,4 vezes sobre a OpenMP e em 1024x1024, 20,4 vezes.
  A serial cresce 4 vezes a cada passo (tempo proporcional a n: reta no gráfico log-log).
- **OpenMP:** com 8 threads (uma por núcleo físico) a aceleração vai de 4,1 a 5,8 vezes a
  partir de 256x256. Com 16 threads (hyperthreading) chega a 7,9 vezes em 4096x4096: as 8
  threads a mais renderam só 36% (1,07 s -> 0,79 s), porque dividem os mesmos 8 núcleos.
  Em imagem pequena as 16 threads atrapalham: o tempo fica preso em ~0,08 s (uns 8 ms por
  iteração) até 1024x1024, pior que a serial até 256x256. Com 8 threads isso não acontece.
  A causa provável é a espera na barreira do fim do `parallel for` quando as threads ocupam
  todos os núcleos lógicos que o WSL enxerga e uma delas é interrompida; não medimos fora
  do WSL para confirmar. Conclusão prática: 8 threads até 1024x1024, 16 daí para cima.
- **CUDA, kernel x cópia:** em 4096x4096 (medianas) os 10 kernels levam 19,5 ms (61% do
  total de 32 ms), a cópia de ida 5,1 ms (16%) e a de volta cerca de 5 ms (o "espera+cópia
  D->H" de 24,7 ms inclui esperar os kernels terminarem). Ou seja, mais ou menos um terço do
  tempo da CUDA é só copiar a imagem. Nas imagens pequenas (até 512x512) os "kernels" medem
  ~1,3 a 1,5 ms qualquer que seja o tamanho: é o custo fixo de lançar, e é ele que faz a GPU
  perder ali.
