/* aniso_omp.c — difusão anisotrópica (Perona-Malik), versão OpenMP
 * Responsável: Matheus · Revisor: Augusto
 *
 * Mesmo filtro da versão serial (aniso_serial.c, porte da OpenCV 5.1.0),
 * com as linhas da imagem divididas entre as threads da CPU.
 *
 * Por que paraleliza sem conflito: na iteração t, cada pixel de dst depende
 * só de src (iteração t-1). Nenhuma thread grava onde outra lê ou grava.
 * Entre uma iteração e a próxima, o fim do "parallel for" é uma barreira:
 * todas as threads terminam antes de trocar src e dst.
 *
 * Uso: ./aniso_omp entrada.ppm saida.ppm <alpha> <K> <niters>
 *      (número de threads: variável OMP_NUM_THREADS; padrão = todos os núcleos)
 * Saída (stdout): omp,largura,altura,niters,tempo_s
 */
#include <errno.h>
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

#include "imagem.h"
#include "tempo.h"

#define CN      3
#define TAB_TAM (255 * CN + 1)

static const int DX[8] = { -1, 1, -1,  0,  1, -1, 0, 1 };
static const int DY[8] = {  0, 0, -1, -1, -1,  1, 1, 1 };

static void monta_tabela(float *exptab, float K)
{
    float sigma   = K * CN * 255.f;
    float isigma2 = 1 / (sigma * sigma);
    for (int k = 0; k < TAB_TAM; k++)
        exptab[k] = expf(-k * k * isigma2);
}

static unsigned char satura(float v)
{
    long r = lrintf(v);
    if (r < 0)   return 0;
    if (r > 255) return 255;
    return (unsigned char)r;
}

static int limita(int v, int max)
{
    if (v < 0)    return 0;
    if (v >= max) return max - 1;
    return v;
}

/* Uma iteração: cada thread recebe um bloco de linhas (schedule static).
 * Todas as variáveis declaradas dentro do laço são privadas de cada thread;
 * src, exptab e alpha são só lidos (compartilhados sem perigo). */
static void passo(const unsigned char *src, unsigned char *dst, int W, int H,
                  const float *exptab, float alpha)
{
    #pragma omp parallel for schedule(static)
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const unsigned char *c = src + IDX(W, x, y, 0);
            float s0 = 0.f, s1 = 0.f, s2 = 0.f;

            for (int k = 0; k < 8; k++) {
                int vx = limita(x + DX[k], W);
                int vy = limita(y + DY[k], H);
                const unsigned char *p = src + IDX(W, vx, vy, 0);

                int d0 = p[0] - c[0];
                int d1 = p[1] - c[1];
                int d2 = p[2] - c[2];
                int nabla = abs(d0) + abs(d1) + abs(d2);
                float w = exptab[nabla];
                s0 += d0 * w;
                s1 += d1 * w;
                s2 += d2 * w;
            }

            unsigned char *d = dst + IDX(W, x, y, 0);
            d[0] = satura(c[0] + alpha * s0);
            d[1] = satura(c[1] + alpha * s1);
            d[2] = satura(c[2] + alpha * s2);
        }
    }   /* <- barreira implícita: ninguém passa daqui antes de todos terminarem */
}

static int le_float(const char *s, float *v)
{
    char *fim;
    errno = 0;
    *v = strtof(s, &fim);
    return (errno != 0 || fim == s || *fim != '\0' || !isfinite(*v)) ? -1 : 0;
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

    float exptab[TAB_TAM];
    monta_tabela(exptab, K);

    Imagem aux;
    if (imagem_criar(&aux, W, H) != 0) {
        imagem_liberar(&img);
        return 1;
    }
    unsigned char *src = img.dados;
    unsigned char *dst = aux.dados;

    fprintf(stderr, "omp: %d threads\n", omp_get_max_threads());

    double t0 = agora();                    /* mede só o filtro (todas as iterações) */
    for (int t = 0; t < niters; t++) {
        passo(src, dst, W, H, exptab, alpha);
        unsigned char *tmp = src; src = dst; dst = tmp;
    }
    double tempo = agora() - t0;

    Imagem saida = { W, H, src };
    int ret = imagem_gravar(argv[2], &saida) == 0 ? 0 : 1;

    imprime_csv("omp", W, H, niters, tempo);

    imagem_liberar(&img);
    imagem_liberar(&aux);
    return ret;
}
