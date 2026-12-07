#!/usr/bin/env bash
# run_tests.sh — testes de corretude das 3 versões
# Responsável: João Pedro Tomaz
#
# Critério: para a mesma entrada e os mesmos parâmetros, OpenMP (1, 2 e 4
# threads) e CUDA têm que gerar a MESMA imagem da serial, byte a byte (cmp).
# Se a OpenCV estiver instalada, a serial também é comparada com ela.
#
# Uso (na raiz do repositório): bash tests/run_tests.sh
# Resultado: results/tests.csv e um resumo no fim.

cd "$(dirname "$0")/.." || exit 1
make -s all || { echo "falhou o make"; exit 1; }

TEM_CUDA=0
if command -v nvcc >/dev/null 2>&1 && make -s cuda; then TEM_CUDA=1; fi
TEM_OPENCV=0
python3 -c "import cv2; cv2.ximgproc" 2>/dev/null && TEM_OPENCV=1
echo "CUDA: $TEM_CUDA | OpenCV para conferir: $TEM_OPENCV"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
mkdir -p results
CSV=results/tests.csv
echo "largura,altura,alpha,K,niters,versao,threads,resultado" > "$CSV"
OK=0; FALHA=0

registra() {  # registra <descrição csv> <0 = passou>
    if [ "$2" -eq 0 ]; then echo "$1,ok" >> "$CSV"; OK=$((OK + 1))
    else echo "$1,FALHOU" >> "$CSV"; FALHA=$((FALHA + 1)); echo "FALHOU: $1"; fi
}

# Tamanhos: 1 pixel, 1 coluna, 1 linha, 2x2, ímpares que não batem com o
# bloco 16x16 da GPU, e um médio. Parâmetros: típico, alpha alto, K grande,
# e 0 iterações (tem que devolver a imagem igual).
TAMANHOS="1x1 1x7 7x1 2x2 17x13 33x31 64x48 640x480"
PARAMS="0.1,0.02,10 0.12,0.1,3 0.05,1.0,25 0.1,0.02,0"

for t in $TAMANHOS; do
    W=${t%x*}; H=${t#*x}
    python3 tests/gera_imagem.py "$W" "$H" "$TMP/in.ppm"
    for p in $PARAMS; do
        IFS=, read -r A K N <<< "$p"
        BASE="$W,$H,$A,$K,$N"
        ./aniso_serial "$TMP/in.ppm" "$TMP/serial.ppm" "$A" "$K" "$N" > /dev/null
        registra "$BASE,serial,1" $?

        if [ "$N" -eq 0 ]; then              # 0 iterações: saída = entrada
            cmp -s "$TMP/in.ppm" "$TMP/serial.ppm"
            registra "$BASE,serial_igual_entrada,1" $?
        fi
        if [ "$TEM_OPENCV" -eq 1 ] && [ "$N" -gt 0 ]; then
            python3 tests/confere_opencv.py "$TMP/in.ppm" "$TMP/serial.ppm" "$A" "$K" "$N" > /dev/null
            registra "$BASE,serial_x_opencv,1" $?
        fi
        for th in 1 2 4; do
            OMP_NUM_THREADS=$th ./aniso_omp "$TMP/in.ppm" "$TMP/omp.ppm" "$A" "$K" "$N" > /dev/null 2>&1 \
                && cmp -s "$TMP/serial.ppm" "$TMP/omp.ppm"
            registra "$BASE,omp,$th" $?
        done
        if [ "$TEM_CUDA" -eq 1 ]; then
            ./aniso_cuda "$TMP/in.ppm" "$TMP/cuda.ppm" "$A" "$K" "$N" > /dev/null 2>&1 \
                && cmp -s "$TMP/serial.ppm" "$TMP/cuda.ppm"
            registra "$BASE,cuda,-" $?
        fi
    done
done

# Entradas erradas: o programa tem que recusar (código de saída != 0).
python3 tests/gera_imagem.py 8 8 "$TMP/in.ppm"
printf 'P6\n8 8\n255\nabc' > "$TMP/cortado.ppm"
for v in serial omp cuda; do
    [ -x "./aniso_$v" ] || continue
    for args in "abc 0.02 5" "0.1 0 5" "0.1 inf 5" "-0.1 0.02 5" "0.1 0.02 -1" "0.1 0.02 2.5"; do
        # shellcheck disable=SC2086
        ! ./aniso_$v "$TMP/in.ppm" "$TMP/o.ppm" $args > /dev/null 2>&1
        registra "8,8,${args// /,},${v}_recusa_argumento,-" $?
    done
    ! ./aniso_$v "$TMP/nao_existe.ppm" "$TMP/o.ppm" 0.1 0.02 5 > /dev/null 2>&1
    registra "-,-,0.1,0.02,5,${v}_recusa_arquivo_inexistente,-" $?
    ! ./aniso_$v "$TMP/cortado.ppm" "$TMP/o.ppm" 0.1 0.02 5 > /dev/null 2>&1
    registra "8,8,0.1,0.02,5,${v}_recusa_ppm_cortado,-" $?
    if [ -w /dev/full ]; then
        ! ./aniso_$v "$TMP/in.ppm" /dev/full 0.1 0.02 5 > /dev/null 2>&1
        registra "8,8,0.1,0.02,5,${v}_detecta_disco_cheio,-" $?
    fi
done

echo
echo "Resultado: $OK passaram, $FALHA falharam (detalhes em $CSV)"
[ "$FALHA" -eq 0 ]
