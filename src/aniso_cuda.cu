/* aniso_cuda.cu — difusão anisotrópica (Perona-Malik), versão CUDA
 * Responsável: Gabriel · Revisor: Renan
 *
 * Mesmo filtro da versão serial (porte da OpenCV 5.1.0), na GPU:
 * cada thread calcula 1 pixel; um lançamento do kernel = 1 iteração.
 *
 * Mapa de dados (detalhes em docs/MAPA-DE-DADOS.md):
 *   host:   img (entrada e saída), exptab
 *   device: d_a, d_b (2 imagens, alternam entre origem e destino), c_exptab
 *   cópias: exptab H->D (1x) · img H->D (1x) · resultado D->H (1x)
 *   entre as iterações nada volta para a CPU.
 *
 * Uso: ./aniso_cuda entrada.ppm saida.ppm <alpha> <K> <niters>
 * Saída (stdout): cuda,largura,altura,niters,tempo_s
 *   tempo = cópia H->D + todas as iterações + cópia D->H
 * No stderr: tempo só dos kernels e só das cópias (para a análise).
 *
 * Compilar com -fmad=false (está no Makefile): sem isso o nvcc junta
 * "a*b + c" numa instrução só (FMA), o arredondamento muda e a imagem
 * deixa de bater byte a byte com a serial.
 */
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cuda_runtime.h>

#include "imagem.h"
#include "tempo.h"

#define CN      3
#define TAB_TAM (255 * CN + 1)
#define BLOCO_X 16                  /* 16 x 16 = 256 threads por bloco */
#define BLOCO_Y 16

/* Confere toda chamada da API CUDA: em erro, mostra onde e sai. */
#define CHECA(chamada)                                                      \
    do {                                                                    \
        cudaError_t e_ = (chamada);                                         \
        if (e_ != cudaSuccess) {                                            \
            fprintf(stderr, "CUDA: %s (%s:%d)\n", cudaGetErrorString(e_),   \
                    __FILE__, __LINE__);                                    \
            exit(1);                                                        \
        }                                                                   \
    } while (0)

/* Memória constante: pequena, só leitura, com cache; todas as threads leem. */
__constant__ float c_exptab[TAB_TAM];
__constant__ int   c_dx[8] = { -1, 1, -1,  0,  1, -1, 0, 1 };
__constant__ int   c_dy[8] = {  0, 0, -1, -1, -1,  1, 1, 1 };

__device__ int limita(int v, int max)
{
    if (v < 0)    return 0;
    if (v >= max) return max - 1;
    return v;
}

/* __float2int_rn = arredonda para o mais próximo (empate -> par), igual ao lrintf. */
__device__ unsigned char satura(float v)
{
    int r = __float2int_rn(v);
    if (r < 0)   return 0;
    if (r > 255) return 255;
    return (unsigned char)r;
}

/* Uma iteração: a thread (x, y) calcula o pixel (x, y) de dst a partir de src. */
__global__ void passo_kernel(const unsigned char *__restrict__ src,
                             unsigned char *__restrict__ dst,
                             int W, int H, float alpha)
{
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    if (x >= W || y >= H)       /* a grade arredonda para cima: sobram threads */
        return;

    const unsigned char *c = src + IDX(W, x, y, 0);
    float s0 = 0.f, s1 = 0.f, s2 = 0.f;

    for (int k = 0; k < 8; k++) {
        int vx = limita(x + c_dx[k], W);
        int vy = limita(y + c_dy[k], H);
        const unsigned char *p = src + IDX(W, vx, vy, 0);

        int d0 = p[0] - c[0];
        int d1 = p[1] - c[1];
        int d2 = p[2] - c[2];
        int nabla = abs(d0) + abs(d1) + abs(d2);
        float w = c_exptab[nabla];
        s0 += d0 * w;
        s1 += d1 * w;
        s2 += d2 * w;
    }

    unsigned char *d = dst + IDX(W, x, y, 0);
    d[0] = satura(c[0] + alpha * s0);
    d[1] = satura(c[1] + alpha * s1);
    d[2] = satura(c[2] + alpha * s2);
}

static void monta_tabela(float *exptab, float K)    /* igual à serial, na CPU */
{
    float sigma   = K * CN * 255.f;
    float isigma2 = 1 / (sigma * sigma);
    for (int k = 0; k < TAB_TAM; k++)
        exptab[k] = expf(-k * k * isigma2);
}

static int le_float(const char *s, float *v)
{
    char *fim;
    errno = 0;
    *v = strtof(s, &fim);
    return (errno != 0 || fim == s || *fim != '\0' || !std::isfinite(*v)) ? -1 : 0;
}

static int le_int(const char *s, int *v)
{
    char *fim;
    errno = 0;
    long l = strtol(s, &fim, 10);
    if (errno != 0 || fim == s || *fim != '\0' || l < 0 || l > 1000000)
        return -1;
    *v = (int)l;
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 6) {
        fprintf(stderr, "uso: %s entrada.ppm saida.ppm <alpha> <K> <niters>\n", argv[0]);
        return 1;
    }

    float alpha, K;
    int niters;
    if (le_float(argv[3], &alpha) != 0 || !(alpha > 0)) {
        fprintf(stderr, "alpha inválido: %s (precisa ser > 0)\n", argv[3]);
        return 1;
    }
    if (le_float(argv[4], &K) != 0 || !(K > 0)) {
        fprintf(stderr, "K inválido: %s (precisa ser > 0)\n", argv[4]);
        return 1;
    }
    if (le_int(argv[5], &niters) != 0) {
        fprintf(stderr, "niters inválido: %s (inteiro de 0 a 1000000)\n", argv[5]);
        return 1;
    }

    Imagem img;
    if (imagem_ler(argv[1], &img) != 0)
        return 1;
    int W = img.largura, H = img.altura;
    size_t bytes = (size_t)W * H * CN;

    float exptab[TAB_TAM];
    monta_tabela(exptab, K);

    /* Fora do tempo: acorda a GPU (a 1ª chamada CUDA demora), reserva memória
     * e manda a tabela de pesos. Igual à serial, que também não mede o malloc. */
    CHECA(cudaFree(0));
    CHECA(cudaMemcpyToSymbol(c_exptab, exptab, sizeof exptab));
    unsigned char *d_a, *d_b;
    CHECA(cudaMalloc(&d_a, bytes));
    CHECA(cudaMalloc(&d_b, bytes));

    dim3 bloco(BLOCO_X, BLOCO_Y);
    dim3 grade((W + BLOCO_X - 1) / BLOCO_X,          /* arredonda para cima */
               (H + BLOCO_Y - 1) / BLOCO_Y);

    cudaEvent_t ev_ini, ev_fim;                      /* tempo só dos kernels */
    CHECA(cudaEventCreate(&ev_ini));
    CHECA(cudaEventCreate(&ev_fim));

    double t0 = agora();
    CHECA(cudaMemcpy(d_a, img.dados, bytes, cudaMemcpyHostToDevice));   /* cópia 1 */
    double t_ida = agora() - t0;

    CHECA(cudaEventRecord(ev_ini));
    unsigned char *src = d_a, *dst = d_b;
    for (int t = 0; t < niters; t++) {
        passo_kernel<<<grade, bloco>>>(src, dst, W, H, alpha);
        CHECA(cudaGetLastError());                  /* erro no lançamento? */
        unsigned char *tmp = src; src = dst; dst = tmp;
        /* não precisa sincronizar: kernels na mesma fila rodam em ordem */
    }
    CHECA(cudaEventRecord(ev_fim));

    double t1 = agora();
    CHECA(cudaMemcpy(img.dados, src, bytes, cudaMemcpyDeviceToHost));   /* cópia 2: espera os kernels */
    double t2      = agora();
    double t_volta = t2 - t1;
    double tempo   = t2 - t0;

    float ms_kernels;
    CHECA(cudaEventSynchronize(ev_fim));
    CHECA(cudaEventElapsedTime(&ms_kernels, ev_ini, ev_fim));
    fprintf(stderr, "cuda: kernels %.6f s | cópia H->D %.6f s | espera+cópia D->H %.6f s\n",
            ms_kernels / 1000.0, t_ida, t_volta);

    int ret = imagem_gravar(argv[2], &img) == 0 ? 0 : 1;
    imprime_csv("cuda", W, H, niters, tempo);

    CHECA(cudaEventDestroy(ev_ini));
    CHECA(cudaEventDestroy(ev_fim));
    CHECA(cudaFree(d_a));
    CHECA(cudaFree(d_b));
    imagem_liberar(&img);
    return ret;
}