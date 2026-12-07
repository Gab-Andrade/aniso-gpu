/* imagem.h — leitura e gravação de imagens PPM (P6, RGB, 8 bits)
 * Responsável: Gabriel · Revisor: Augusto
 */
#ifndef IMAGEM_H
#define IMAGEM_H

#include <stddef.h>

/* O nvcc compila o .cu como C++; isto deixa as funções em C visíveis lá. */
#ifdef __cplusplus
extern "C" {
#endif

/* Igual à OpenCV (CV_8UC3): 3 canais de 8 bits por pixel, linha após linha. */
typedef struct {
    int largura;
    int altura;
    unsigned char *dados;   /* largura * altura * 3 bytes (R,G,B intercalados) */
} Imagem;

/* Posição do canal c (0=R, 1=G, 2=B) do pixel (x, y) no vetor dados. */
#define IDX(largura, x, y, c) ((((size_t)(y) * (largura)) + (x)) * 3 + (c))

/* Todas devolvem 0 se deu certo e -1 em erro (com mensagem no stderr). */
int  imagem_criar(Imagem *img, int largura, int altura);
int  imagem_ler(const char *caminho, Imagem *img);
int  imagem_gravar(const char *caminho, const Imagem *img);
void imagem_liberar(Imagem *img);

#ifdef __cplusplus
}
#endif

#endif /* IMAGEM_H */