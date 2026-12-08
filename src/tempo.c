/* tempo.c — medição de tempo e saída CSV
 * Responsável: Pedro Salles · Revisor: Augusto
 * (adaptado do tempo.c do seminário MPI)
 */
#define _POSIX_C_SOURCE 200809L   /* libera o clock_gettime */
#include <stdio.h>
#include <time.h>
#include "tempo.h"

double agora(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

void imprime_csv(const char *versao, int largura, int altura, int niters,
                 double tempo)
{
    printf("%s,%d,%d,%d,%.6f\n", versao, largura, altura, niters, tempo);
}
