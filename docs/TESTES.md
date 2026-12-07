# Testes e desempenho

**Responsáveis:** João Pedro Tomaz (corretude) e José Neto (desempenho)

## Ambiente
- Corretude rodada em: Intel Core i5-1145G7 @ 2.60GHz (4 núcleos físicos, 8 threads), CachyOS Linux (Kernel 7.3.6-1-cachyos) *(CUDA a rodar no Google Colab com GPU T4)*
- gcc: `gcc (GCC) 16.2.1 20261122`
- nvcc: *(aguardando execução da versão CUDA)*

## 1. Corretude (João Pedro Tomaz)

Critério: OpenMP e CUDA geram a **mesma imagem** da serial, byte a byte (`cmp`),
e a serial bate com a OpenCV 5.1.0 (`tests/confere_opencv.py`).

Como rodar: `bash tests/run_tests.sh`

| O que foi testado | Casos | Passaram |
|---|---|---|
| Serial roda | *(aguardando `aniso_serial.c`)* | |
| Serial = entrada com 0 iterações | *(aguardando `aniso_serial.c`)* | |
| Serial = OpenCV | *(aguardando `aniso_serial.c`)* | |
| OpenMP = serial (1, 2 e 4 threads) | *(aguardando `aniso_omp.c`)* | |
| CUDA = serial | *(aguardando execução em GPU)* | |
| Recusa entradas erradas | *(aguardando binários)* | |
| **Total** | | |

Tabela completa: `results/tests.csv`.

Observações:
- Scripts de teste (`tests/gera_imagem.py`, `tests/confere_opencv.py` e `tests/run_tests.sh`) prontos e validados.
- A bateria completa será executada assim que `src/tempo.c`, `src/aniso_serial.c` (Pedro Salles) e `src/aniso_omp.c` (Matheus) forem publicados no repositório.

## 2. Desempenho (José Neto)

(seção do José Neto)

## 3. Análise (José Neto)

(seção do José Neto)
