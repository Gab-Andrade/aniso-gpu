#!/usr/bin/env bash
# run_bench.sh — mede o tempo das 3 versões conforme o tamanho da imagem (n)
# Responsável: José Neto
#
# Para cada tamanho N x N: gera a imagem, roda cada versão REPS vezes e
# guarda todas as medições em results/bench.csv. O gráfico sai do plot.py
# (que usa a MEDIANA das repetições).
#
# A versão CUDA também diz no stderr quanto do tempo foi kernel e quanto foi
# cópia; isso vai para results/cuda_detalhe.csv (usado na análise).
#
# Uso (na raiz do repositório):  bash bench/run_bench.sh
# Opções por variável:  TAMANHOS="256 512" NITERS=10 REPS=5 THREADS=8 bash bench/run_bench.sh

cd "$(dirname "$0")/.." || exit 1
TAMANHOS=${TAMANHOS:-"256 512 1024 2048 4096"}
NITERS=${NITERS:-10}
REPS=${REPS:-5}
ALPHA=0.1
K=0.02

make -s all || exit 1
VERSOES="serial omp"
if command -v nvcc >/dev/null 2>&1 && make -s cuda; then VERSOES="$VERSOES cuda"; fi
# Threads da versão OpenMP. Pode ser uma lista ("8 16"): cada valor vira uma
# curva no gráfico (ex.: núcleos físicos x todos os núcleos lógicos).
THREADS=${THREADS:-$(nproc)}

# As imagens ficam no disco do Linux (/tmp), nunca em /mnt/c: ler do disco do
# Windows pelo WSL é muito mais lento (lição do seminário MPI).
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

mkdir -p results
{
    echo "data: $(date '+%d/%m/%Y %H:%M')"
    echo "cpu: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | xargs)"
    echo "nucleos (nproc): $(nproc) | threads OpenMP: $THREADS"
    if command -v nvidia-smi >/dev/null 2>&1; then
        echo "gpu: $(nvidia-smi --query-gpu=name,memory.total --format=csv,noheader)"
    fi
    echo "niters: $NITERS | repeticoes: $REPS | alpha: $ALPHA | K: $K"
} > results/maquina.txt
cat results/maquina.txt

CSV=results/bench.csv
DET=results/cuda_detalhe.csv
echo "versao,largura,altura,niters,tempo_s,threads" > "$CSV"
case "$VERSOES" in *cuda*)
    echo "largura,altura,rep,kernels_s,copia_h2d_s,espera_copia_d2h_s" > "$DET" ;;
esac

for N in $TAMANHOS; do
    python3 tests/gera_imagem.py "$N" "$N" "$TMP/in.ppm"
    for v in $VERSOES; do
        lista=1; [ "$v" = omp ] && lista=$THREADS; [ "$v" = cuda ] && lista=-
        for th in $lista; do
            nt=$th; [ "$v" = omp ] || nt=1
            for r in $(seq "$REPS"); do
                linha=$(OMP_NUM_THREADS=$nt ./aniso_$v "$TMP/in.ppm" "$TMP/out.ppm" \
                        $ALPHA $K "$NITERS" 2>"$TMP/err") \
                    || { echo "erro: $v N=$N"; cat "$TMP/err"; exit 1; }
                echo "$linha,$th" >> "$CSV"
                echo "N=$N $v (threads $th) rep $r: $(echo "$linha" | cut -d, -f5) s"
                if [ "$v" = cuda ]; then    # "cuda: kernels X s | cópia H->D Y s | espera+cópia D->H Z s"
                    partes=$(grep '^cuda: kernels' "$TMP/err" | grep -o '[0-9]\+\.[0-9]\+' | paste -sd, -)
                    echo "$N,$N,$r,$partes" >> "$DET"
                fi
            done
        done
    done
done
echo "Medições em $CSV. Agora rode: python3 bench/plot.py"
