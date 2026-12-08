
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

Revisão feita em 08/12/2026 sobre o commit `cc63494`, lendo cada arquivo inteiro e
rodando os testes (gcc 13, `-O2`, e também com `-fsanitize=address,undefined`).
Comparação com a OpenCV 5.1.0 de verdade (`opencv-contrib-python-headless` 5.1.0) e
com o `anisodiff.cpp` original da tag 5.1.0.

#### Índices
- [x] `IDX(W, x, y, c)` (`imagem.h:22`) calcula `(y·W + x)·3 + c` e converte `y` para `size_t` antes de multiplicar: não estoura `int` em 4096×4096×3.
- [x] Em `passo`, o vizinho é limitado por `limita` **antes** do `IDX` (`aniso_serial.c:70-72`, `aniso_omp.c:67-69`). Pixel (0, 0) com vizinho (−1, −1) vira (0, 0). Testado com ASan em 1×1, 1×7, 7×1, 2×2 e 17×13: nenhum acesso fora.
- [x] `TAB_TAM = 255·3 + 1 = 766` (`aniso_serial.c:28`, `aniso_omp.c:26`): `exptab[765]` existe. Xadrez preto/branco (todo vizinho com nabla = 765) roda limpo no ASan. A OpenCV original tem 765 posições: ver A2.
- [x] A ordem dos 8 vizinhos `DX`/`DY` é a mesma do `tab[]` da OpenCV (`anisodiff.cpp:100`): esquerda, direita, as 3 de cima, as 3 de baixo.

#### Leitura de dados e erros (`imagem.c`, `main`)
- [x] O cabeçalho aceita comentário `#` em linha própria e recusa máximo ≠ 255 (testado com 65535). Comentário colado no número: ver A5.
- [x] `imagem_criar` confere `largura > SIZE_MAX / 3 / altura` **antes** de multiplicar (`imagem.c:56`); 0×5 e 99999×99999 são recusados com mensagem; largura > `INT_MAX` é recusada no `ler_numero`.
- [x] `fread` (`imagem.c:98`), `fwrite` e `fclose` (`imagem.c:117-121`) e `malloc` (`imagem.c:61`) são conferidos. Gravar em `/dev/full` dá "erro ao gravar" e código 1 (o erro só aparece no `fclose`, que é conferido).
- [x] `strtof`/`strtol` com `fim`, `errno` e `isfinite`: recusam `abc`, `10x`, `1e3` (niters), `-1`, `nan`, `inf`, `1e39`, `0` e K negativo. Valores finitos mas extremos passam: ver A3 e A4.
- [x] Memória e arquivos liberados também nos caminhos de erro (arquivo cortado, `/dev/full`, falha no `imagem_criar` do auxiliar): o ASan/LeakSanitizer não acusou vazamento.

#### OpenMP: sincronização e dados compartilhados (`aniso_omp.c`)
- [x] Nenhuma thread grava onde outra lê ou grava: `dst` só é gravado no pixel `(x, y)` da linha da própria thread; `src` e `exptab` são só lidos.
- [x] `x`, `c`, `s0..s2`, `k`, `vx`, `vy`, `p`, `d0..d2`, `nabla`, `w`, `d` são declaradas dentro do laço, então são privadas. `y` é privada por ser a variável do `parallel for`.
- [x] A troca `src ↔ dst` (`aniso_omp.c:151`) fica fora de `passo`, depois da barreira implícita do fim do `parallel for` (`aniso_omp.c:86`).
- [x] Faz as mesmas contas da serial: o `diff` entre os dois arquivos só mostra comentários, o `#pragma`, o `fprintf` do número de threads e o nome no CSV. Saída idêntica à serial (`cmp`) com 1, 2, 3, 5, 8, 13, 16 e 32 threads em 1023×517 (linhas não divisíveis pelo número de threads), 20 iterações.

#### Medição de tempo
- [x] As três versões medem só o filtro: ler e gravar arquivo e montar a tabela ficam fora. Na CUDA, o intervalo inclui a cópia H→D da imagem, os kernels e a cópia D→H (`aniso_cuda.cu:176-192`).
- [x] O relógio é `CLOCK_MONOTONIC` (`tempo.c:13`).

#### Resultado dos testes
- `bash tests/run_tests.sh`: 157 de 178 passaram. **Todas as 21 falhas são `serial_x_opencv` com 2 ou mais iterações**; OpenMP = serial em 100% dos casos. Causa: A1 (bug da OpenCV, não nosso).
- Aplicando a OpenCV 1 iteração por vez (`n` chamadas com `niters = 1`), a serial bate byte a byte nos mesmos 24 casos (8 tamanhos × 3 parâmetros).

## Registro

### Renan

| # | Data | Arquivo | O que foi apontado | Como foi resolvido | Commit |
|---|---|---|---|---|---|
| — | 08/12/2026 | `src/aniso_cuda.cu` | Revisão estática concluída. Todos os critérios previstos foram verificados. | Nenhuma correção necessária no escopo da revisão. | — |
| — | 08/12/2026 | `docs/MAPA-DE-DADOS.md` | Documentação consistente com a implementação CUDA. | Nenhuma correção necessária. | — |

### Augusto

| # | Data | Arquivo | O que foi apontado | Como foi resolvido | Commit |
|---|---|---|---|---|---|
| A1 | 08/12/2026 | `tests/confere_opencv.py:27` (autor: João Pedro Tomaz) e `anisodiff.cpp:282` (OpenCV) | **Bug da OpenCV original, aparece no nosso teste.** A partir da 2ª iteração, a OpenCV chama `copyMakeBorder` com `src` sendo uma ROI do próprio buffer de destino, sem `BORDER_ISOLATED`. Aí a função não replica a borda: usa o que já estava na margem do buffer, que é lixo de iterações antigas ou memória nunca inicializada. Resultado: com `niters ≥ 2` a OpenCV muda os pixels da borda **e não é determinística** (5 chamadas iguais em 64×48 deram resultados diferentes). Com `niters = 1` bate 100% com a serial. É a causa das 21 falhas do `run_tests.sh`. | Pendente (João Pedro). Sugestão: no `confere_opencv.py`, chamar a OpenCV `n` vezes com `niters = 1` (cada chamada começa com a borda certa) e registrar o bug em `docs/TESTES.md`. Testado: 24 de 24 iguais. | — |
| A2 | 08/12/2026 | `anisodiff.cpp:259-263` (OpenCV) | **Bug da OpenCV original.** `exptab` tem `255*3 = 765` posições (0 a 764), mas `nabla` chega a 765 (preto ao lado de branco): leitura fora do vetor nas linhas 149-152 (SIMD) e 184 (escalar). Na prática a OpenCV leu ≈ 0 e não difundiu: no xadrez preto/branco 16×16 com K = 1 a diferença para a nossa versão chega a 47 níveis, e com K = 100 a 127. Com K = 0,02 não aparece (o peso certo já é ≈ 0). | Nada a corrigir no nosso código: `TAB_TAM = 766` está certo nas 3 versões. Fica como achado para os slides. Imagens com nabla = 765 e K grande vão diferir da OpenCV por causa dela. | — |
| A3 | 08/12/2026 | `src/aniso_serial.c:35-41`, `src/aniso_omp.c:31-37` (autores: Pedro Salles, Matheus) | K finito e > 0, mas muito pequeno (ex.: `1e-25`), passa na validação. Aí `sigma²` vai a 0 ou a um subnormal, `isigma2 = inf` e `exptab[0] = exp(-0·inf) = NaN`. Todo pixel com um vizinho igual a ele vira NaN e depois 0. Na borda isso sempre acontece, porque ela replica o próprio pixel: em 17×13, 56 de 221 pixels ficaram pretos. A OpenCV também quebra, porque só confere `K != 0`. A `monta_tabela` da CUDA é igual (`aniso_cuda.cu:102`, avisar o Renan). | Pendente. Sugestão: no `main`, recusar K quando `1/(K·3·255)²` não for finito, ou impor um mínimo (ex.: `K >= 1e-6`), com a mesma regra nas 3 versões. | — |
| A4 | 08/12/2026 | `src/aniso_serial.c:45-51`, `src/aniso_omp.c:39-45` (autores: Pedro Salles, Matheus) | Prioridade baixa. Com `alpha` enorme mas finito (ex.: `1e30`), `c + alpha·s` passa do alcance de `long`. Aí `lrintf` devolve `LONG_MIN` e `satura` dá 0 onde deveria dar 255: no xadrez preto/branco, o pixel preto que devia virar branco continua preto. | Pendente. Sugestão: limitar `alpha` no `main` (com `alpha ≤ 1/8` o novo valor é uma média ponderada dos vizinhos e nunca sai de 0..255), ou limitar o `float` a 0..255 antes do `lrintf`. | — |
| A5 | 08/12/2026 | `src/imagem.c:39` (autor: Gabriel) | Prioridade baixa. `ler_numero` recusa comentário colado no número (`255#c\n`), que a especificação do PPM permite e a OpenCV aceita. Os arquivos gerados pelo grupo e pela OpenCV não têm isso. | Pendente. Sugestão: aceitar `c == '#'` como fim do número e pular até o fim da linha. Opcional: pode ficar como limitação documentada. | — |
| A6 | 08/12/2026 | `Makefile:7` (autor: Gabriel) | Observação preventiva. Com `-std=gnu11` o gcc pode fundir `a*b + c` em FMA se alguém compilar com `-march=native`: o binário gerou 7 `vfmadd`. Neste teste a saída ficou igual, mas não há garantia. É o mesmo motivo do `-fmad=false` na CUDA. | Pendente. Sugestão: acrescentar `-ffp-contract=off` ao `CFLAGS`. | — |

## Situação final

- `src/aniso_cuda.cu`: ☑ aprovado na revisão estática (Renan)
- `docs/MAPA-DE-DADOS.md`: ☑ aprovado (Renan)
- `src/aniso_serial.c`: ☐ aprovado (Augusto): índices, bordas e contas corretos; aguardando A3 e A4
- `src/aniso_omp.c`: ☐ aprovado (Augusto): sem condição de corrida, igual à serial byte a byte; aguardando A3 e A4
- `src/imagem.c` / `src/imagem.h`: ☐ aprovado (Augusto): aguardando A5 (opcional)
- `src/tempo.c` / `src/tempo.h`: ☑ aprovado (Augusto)
