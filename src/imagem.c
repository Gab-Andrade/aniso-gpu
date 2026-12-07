/* imagem.c — leitura e gravação de imagens PPM (P6, RGB, 8 bits)
 * Responsável: Gabriel · Revisor: Augusto
 *
 * Formato P6:  "P6" <largura> <altura> <255> <1 espaço> <bytes RGB...>
 * O cabeçalho pode ter comentários começando com '#'.
 */
#include "imagem.h"

#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Lê um número do cabeçalho, pulando espaços e comentários.
 * Consome exatamente 1 caractere depois do número (o separador). */
static int ler_numero(FILE *f, int *valor)
{
    int c;
    for (;;) {
        c = fgetc(f);
        if (c == '#') {                       /* comentário: pula até o fim da linha */
            while (c != '\n' && c != EOF)
                c = fgetc(f);
        } else if (!isspace(c)) {
            break;
        }
    }
    if (c == EOF || !isdigit(c))
        return -1;

    long v = 0;
    while (isdigit(c)) {
        v = v * 10 + (c - '0');
        if (v > INT_MAX)
            return -1;
        c = fgetc(f);
    }
    if (c != EOF && !isspace(c))
        return -1;

    *valor = (int)v;
    return 0;
}

int imagem_criar(Imagem *img, int largura, int altura)
{
    img->largura = 0;
    img->altura  = 0;
    img->dados   = NULL;

    if (largura <= 0 || altura <= 0) {
        fprintf(stderr, "imagem: tamanho inválido %d x %d\n", largura, altura);
        return -1;
    }
    /* confere estouro antes de multiplicar */
    if ((size_t)largura > SIZE_MAX / 3 / sizeof(float) / (size_t)altura) {
        fprintf(stderr, "imagem: %d x %d é grande demais\n", largura, altura);
        return -1;
    }
    size_t n = (size_t)largura * altura * 3;
    img->dados = malloc(n * sizeof(float));
    if (img->dados == NULL) {
        fprintf(stderr, "imagem: sem memória para %d x %d\n", largura, altura);
        return -1;
    }
    img->largura = largura;
    img->altura  = altura;
    return 0;
}

int imagem_ler(const char *caminho, Imagem *img)
{
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) {
        perror(caminho);
        return -1;
    }

    int largura, altura, maximo;
    if (fgetc(f) != 'P' || fgetc(f) != '6' ||
        ler_numero(f, &largura) != 0 ||
        ler_numero(f, &altura)  != 0 ||
        ler_numero(f, &maximo)  != 0) {
        fprintf(stderr, "%s: não é um PPM P6 válido\n", caminho);
        fclose(f);
        return -1;
    }
    if (maximo != 255) {
        fprintf(stderr, "%s: só PPM de 8 bits (máximo 255), veio %d\n", caminho, maximo);
        fclose(f);
        return -1;
    }
    if (imagem_criar(img, largura, altura) != 0) {
        fclose(f);
        return -1;
    }

    size_t n = (size_t)largura * altura * 3;
    unsigned char *bytes = malloc(n);
    if (bytes == NULL) {
        fprintf(stderr, "%s: sem memória\n", caminho);
        imagem_liberar(img);
        fclose(f);
        return -1;
    }
    if (fread(bytes, 1, n, f) != n) {
        fprintf(stderr, "%s: arquivo cortado (faltam pixels)\n", caminho);
        free(bytes);
        imagem_liberar(img);
        fclose(f);
        return -1;
    }
    for (size_t i = 0; i < n; i++)
        img->dados[i] = (float)bytes[i];

    free(bytes);
    fclose(f);
    return 0;
}

int imagem_gravar(const char *caminho, const Imagem *img)
{
    FILE *f = fopen(caminho, "wb");
    if (f == NULL) {
        perror(caminho);
        return -1;
    }

    size_t n = (size_t)img->largura * img->altura * 3;
    unsigned char *bytes = malloc(n);
    if (bytes == NULL) {
        fprintf(stderr, "%s: sem memória\n", caminho);
        fclose(f);
        return -1;
    }
    for (size_t i = 0; i < n; i++) {        /* float -> byte, com limite e arredondamento */
        float v = img->dados[i];
        if (v < 0.0f)   v = 0.0f;
        if (v > 255.0f) v = 255.0f;
        bytes[i] = (unsigned char)(v + 0.5f);
    }

    int ok = fprintf(f, "P6\n%d %d\n255\n", img->largura, img->altura) > 0
          && fwrite(bytes, 1, n, f) == n;
    free(bytes);

    if (fclose(f) != 0)                     /* fclose também grava o que estava no buffer */
        ok = 0;
    if (!ok) {
        fprintf(stderr, "%s: erro ao gravar\n", caminho);
        return -1;
    }
    return 0;
}

void imagem_liberar(Imagem *img)
{
    free(img->dados);
    img->dados   = NULL;
    img->largura = 0;
    img->altura  = 0;
}