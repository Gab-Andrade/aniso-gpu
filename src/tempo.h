/* tempo.h — medição de tempo e saída CSV (usado pelas 3 versões)
 * Responsável: Pedro Salles · Revisor: Augusto
 * (adaptado do tempo.h do seminário MPI)
 */
#ifndef TEMPO_H
#define TEMPO_H

#ifdef __cplusplus
extern "C" {
#endif

/* Relógio em segundos (monotônico: não pula se o relógio do PC mudar). */
double agora(void);

/* Imprime uma linha CSV: versao,largura,altura,niters,tempo_s */
void imprime_csv(const char *versao, int largura, int altura, int niters,
                 double tempo);

#ifdef __cplusplus
}
#endif

#endif /* TEMPO_H */
