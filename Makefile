# aniso-gpu — compilação das três versões
#   make         -> serial e OpenMP (qualquer PC)
#   make cuda    -> versão CUDA (precisa do nvcc: placa NVIDIA ou Colab)
#   make clean   -> apaga os executáveis

CC     = gcc
CFLAGS = -O2 -Wall -Wextra -std=gnu11
LIBS   = -lm
NVCC   = nvcc
NVFLAGS = -O2 -fmad=false

COMUM = src/imagem.c src/tempo.c

all: aniso_serial aniso_omp

aniso_serial: src/aniso_serial.c $(COMUM)
	$(CC) $(CFLAGS) -o $@ src/aniso_serial.c $(COMUM) $(LIBS)

aniso_omp: src/aniso_omp.c $(COMUM)
	$(CC) $(CFLAGS) -fopenmp -o $@ src/aniso_omp.c $(COMUM) $(LIBS)

cuda: aniso_cuda

aniso_cuda: src/aniso_cuda.cu $(COMUM)
	$(NVCC) $(NVFLAGS) -o $@ src/aniso_cuda.cu $(COMUM)

clean:
	rm -f aniso_serial aniso_omp aniso_cuda

.PHONY: all cuda clean