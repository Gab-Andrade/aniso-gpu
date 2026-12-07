# Mapa de dados — host (CPU) e device (GPU)

**Responsável:** Gabriel · **Revisor:** Renan
**Código:** `src/aniso_cuda.cu`

A CPU e a GPU têm memórias **separadas**. Todo dado que a GPU usa precisa ser
copiado para lá, e o resultado precisa ser copiado de volta. Copiar é caro,
então o objetivo é copiar **o mínimo possível**.

## Onde cada dado mora

| Dado | Onde | Tamanho | Quem cria | Para quê |
|---|---|---|---|---|
| `img.dados` | host | W·H·3 bytes | `imagem_ler` | imagem de entrada; no fim recebe o resultado |
| `exptab` | host | 766 floats (~3 KB) | `monta_tabela` | pesos `exp(-(nabla/sigma)²)` |
| `c_exptab` | device, memória constante | 766 floats | `cudaMemcpyToSymbol` | a mesma tabela, lida por todas as threads |
| `c_dx`, `c_dy` | device, memória constante | 8 + 8 ints | fixos no código | posição dos 8 vizinhos |
| `d_a` | device, memória global | W·H·3 bytes | `cudaMalloc` | imagem (origem ou destino, alterna) |
| `d_b` | device, memória global | W·H·3 bytes | `cudaMalloc` | imagem (destino ou origem, alterna) |

## Cópias (todas)

| # | Quando | De → Para | O quê | Quantas vezes | Dentro do tempo medido? |
|---|---|---|---|---|---|
| 1 | antes de medir | host → device | `exptab` → `c_exptab` | 1 | não |
| 2 | início | host → device | `img.dados` → `d_a` | 1 | **sim** |
| 3 | fim | device → host | buffer com o resultado → `img.dados` | 1 | **sim** |

**Durante as iterações não há nenhuma cópia.** A cada iteração só os
ponteiros `src` e `dst` trocam de lugar (`d_a ↔ d_b`); os dados não se movem.

```mermaid
sequenceDiagram
    participant H as Host (CPU)
    participant D as Device (GPU)

    Note over H: lê a imagem (imagem_ler)<br/>monta exptab
    H->>D: exptab → c_exptab (memória constante)
    Note over D: cudaMalloc d_a, d_b
    Note over H: começa a medir o tempo
    H->>D: cópia 2: imagem → d_a
    loop t = 1 .. niters
        H->>D: lança passo_kernel(src, dst)
        Note over D: cada thread: 1 pixel de dst<br/>a partir de src e 8 vizinhos
        Note over H: troca src ↔ dst (só ponteiros)
    end
    D->>H: cópia 3: resultado (src) → img.dados
    Note over H: para de medir · grava a imagem
    Note over D: cudaFree d_a, d_b
```

## Qual buffer tem o resultado no fim?

| niters | depois das trocas, `src` aponta para |
|---|---|
| 0 | `d_a` (a própria entrada: imagem igual) |
| 1 | `d_b` |
| 2 | `d_a` |
| par | `d_a` · ímpar: `d_b` |

Por isso a cópia de volta usa **sempre `src`**, e não um buffer fixo.

## Threads

- Bloco de **16 × 16 = 256 threads**; a grade tem
  `⌈W/16⌉ × ⌈H/16⌉` blocos (arredonda para cima).
- A thread (x, y) calcula o pixel (x, y).
- Threads que caem fora da imagem (quando W ou H não é múltiplo de 16) saem
  logo no começo: `if (x >= W || y >= H) return;`.

## Sincronização

- Kernels lançados na mesma fila (stream padrão) rodam **em ordem**: a
  iteração t+1 só começa quando a t terminou. Por isso não há
  `cudaDeviceSynchronize` dentro do laço.
- A cópia 3 (`cudaMemcpy` de volta) é bloqueante e entra na mesma fila: ela
  espera o último kernel terminar antes de copiar.