/* aniso_serial.c — difusão anisotrópica (Perona-Malik), versão serial
 * Responsável: Pedro Salles · Revisor: Augusto
 *
 * Porte em C da função cv::ximgproc::anisotropicDiffusion da OpenCV
 * (opencv_contrib 5.1.0, modules/ximgproc/src/anisodiff.cpp),
 * trecho escalar da classe ADBody + laço de iterações.
 *
 * A cada iteração, cada pixel olha os 8 vizinhos:
 *   delta = vizinho - pixel               (por canal)
 *   nabla = |delta_R| + |delta_G| + |delta_B|
 *   w      = exp(-(nabla / sigma)^2)      (tabela pronta; sigma = K*3*255)
 *   soma += delta * w
 *   novo   = arredonda(pixel + alpha * soma), limitado a 0..255
 * Fora da imagem, repete o pixel da borda (BORDER_REPLICATE da OpenCV).
 *
 * Uso: ./aniso_serial entrada.ppm saida.ppm <alpha> <K> <niters>
 * Saída (stdout): serial,largura,altura,niters,tempo_s
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "imagem.h"
#include "tempo.h"

#define CN      3                /* canais por pixel */
#define TAB_TAM (255 * CN + 1)   /* nabla vai de 0 a 765 (a OpenCV usa 765: ver docs) */

/* Os 8 vizinhos, na mesma ordem da OpenCV (a ordem muda o arredondamento). */
static const int DX[8] = { -1, 1, -1, 0, 1, -1, 0, 1 };
static const int DY[8] = { 0, 0, -1, -1, -1, 1, 1, 1 };

/* Tabela de pesos: exptab[nabla] = exp(-nabla^2 / sigma^2). Calculada 1 vez. */
static void monta_tabela(float *exptab, float K)
{
    float sigma   = K * CN * 255.f;
    float isigma2 = 1 / (sigma * sigma);
    for (int k = 0; k < TAB_TAM; k++)
        exptab[k] = expf(-k * k * isigma2);
}

/* float -> byte do jeito da OpenCV (saturate_cast<uchar>):
 * arredonda para o mais próximo e limita a 0..255. */
static unsigned char satura(float v)
{
    long r = lrintf(v);
    if (r < 0)   return 0;
    if (r > 255) return 255;
    return (unsigned char)r;
}

static int limita(int v, int max)   /* BORDER_REPLICATE: fica dentro de 0..max-1 */
{
    if (v < 0)    return 0;
    if (v >= max) return max - 1;
    return v;
}

/* Uma iteração do filtro: lê src, grava dst (nunca o mesmo vetor). */
static void passo(const unsigned char *src, unsigned char *dst, int W, int H,
                  const float *exptab, float alpha)
{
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
    }
}

/* Lê um número real/inteiro de argv, sem aceitar lixo (lição do seminário MPI).
 * strtof aceita "inf" e "nan": isfinite recusa os dois. */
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

    /* Dois buffers: a cada iteração lê de um e grava no outro, depois troca. */
    Imagem aux;
    if (imagem_criar(&aux, W, H) != 0) {
        imagem_liberar(&img);
        return 1;
    }
    unsigned char *src = img.dados;
    unsigned char *dst = aux.dados;

    double t0 = agora();                    /* mede só o filtro (todas as iterações) */
    for (int t = 0; t < niters; t++) {
        passo(src, dst, W, H, exptab, alpha);
        unsigned char *tmp = src; src = dst; dst = tmp;
    }
    double tempo = agora() - t0;

    Imagem saida = { W, H, src };           /* src aponta para o resultado final */
    int ret = imagem_gravar(argv[2], &saida) == 0 ? 0 : 1;

    imprime_csv("serial", W, H, niters, tempo);

    imagem_liberar(&img);
    imagem_liberar(&aux);
    return ret;
}
