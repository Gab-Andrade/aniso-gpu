
# Registro de revisões — aniso-gpu

**Revisores:** Renan e Augusto  
**Regra:** quem desenvolve um trecho não revisa esse trecho.

| Arquivo | Autor | Revisor |
|---|---|---|
| `src/aniso_cuda.cu` | Gabriel | Renan |
| `docs/MAPA-DE-DADOS.md` | Gabriel | Renan |
| `src/imagem.c`, `src/imagem.h` | Gabriel | Augusto |
| `src/aniso_serial.c` | Pedro Salles | Augusto |
| `src/tempo.c`, `src/tempo.h` | Pedro Salles | Augusto |
| `src/aniso_omp.c` | Matheus | Augusto |

## Checklist de revisão

### Renan — CUDA e mapa de dados

#### Índices e limites
- [x] Cálculo correto dos índices `x` e `y` das threads.
- [x] Arredondamento da grade de blocos para cima.
- [x] Limitação dos índices dos vizinhos antes do acesso à imagem.
- [x] Proteção contra acessos fora dos limites com `if (x >= W || y >= H)`.

#### Cópias e memória
- [x] Quantidade correta de transferências entre host e device, sem cópias dentro do laço de iterações.
- [x] Tamanho das alocações e cópias calculado com `size_t`.
- [x] Cópia final utilizando o buffer correto para iterações pares, ímpares e zero.
- [x] Liberação da memória alocada na GPU no fluxo normal.
- [x] Mapa de dados consistente com a implementação CUDA.

#### Sincronizações
- [x] Ordenação dos kernels na mesma stream, sem necessidade de sincronização explícita entre iterações.
- [x] Cópia final bloqueante, garantindo a conclusão dos kernels.
- [x] Intervalo de medição de tempo consistente com a metodologia definida.

#### Erros e resultado
- [x] Verificação das chamadas CUDA com `CHECA` e dos lançamentos com `cudaGetLastError`.
- [x] Presença da flag `-fmad=false` no Makefile.
- [x] Lógica de arredondamento compatível com a versão serial.

### Augusto — versões CPU e funções auxiliares

Pendente de preenchimento pelo revisor responsável.

## Registro

### Renan

| # | Data | Arquivo | O que foi apontado | Como foi resolvido | Commit |
|---|---|---|---|---|---|
| — | 08/12/2026 | `src/aniso_cuda.cu` | Revisão estática concluída. Todos os critérios previstos foram verificados. | Nenhuma correção necessária no escopo da revisão. | — |
| — | 08/12/2026 | `docs/MAPA-DE-DADOS.md` | Documentação consistente com a implementação CUDA. | Nenhuma correção necessária. | — |

### Augusto

| # | Data | Arquivo | O que foi apontado | Como foi resolvido | Commit |
|---|---|---|---|---|---|
| A1 | | | | | |

## Situação final

- `src/aniso_cuda.cu`: ☑ aprovado na revisão estática (Renan)
- `docs/MAPA-DE-DADOS.md`: ☑ aprovado (Renan)
- `src/aniso_serial.c`: ☐ aprovado (Augusto)
- `src/aniso_omp.c`: ☐ aprovado (Augusto)
- `src/imagem.c` / `src/imagem.h`: ☐ aprovado (Augusto)
- `src/tempo.c` / `src/tempo.h`: ☐ aprovado (Augusto)
