/* imagem.h — leitura e gravação de imagens PPM (P6, RGB, 8 bits)
 * Responsável: Gabriel · Revisor: Augusto
 */
#ifndef IMAGEM_H
#define IMAGEM_H

/* O nvcc compila o .cu como C++; isto deixa as funções em C visíveis lá. */
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int largura;
    int altura;
    float *dados;   /* largura * altura * 3 valores (R,G,B intercalados), 0..255 */
} Imagem;

/* Posição do canal c (0=R, 1=G, 2=B) do pixel (x, y) no vetor dados. */
#define IDX(img, x, y, c) ((((size_t)(y) * (img)->largura) + (x)) * 3 + (c))

/* Todas devolvem 0 se deu certo e -1 em erro (com mensagem no stderr). */
int  imagem_criar(Imagem *img, int largura, int altura);
int  imagem_ler(const char *caminho, Imagem *img);
int  imagem_gravar(const char *caminho, const Imagem *img);
void imagem_liberar(Imagem *img);

#ifdef __cplusplus
}
#endif

#endif /* IMAGEM_H */