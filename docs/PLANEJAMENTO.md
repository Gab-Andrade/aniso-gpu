# Planejamento — aniso-gpu (Seminário GPU, GSI059)

**Disciplina:** Programação Paralela — prof. Gilberto Nakamura
**Tema:** portar para GPU o filtro de difusão anisotrópica (Perona-Malik) da OpenCV
**Gestor:** Gabriel
**Data do seminário:** 08/12/2026
**Última atualização:** 08/12/2026

> Documento vivo: atualizado a cada entrega (seção "Andamento" no fim).

## Objetivo

Pegar um código aberto e conhecido, a função `anisotropicDiffusion` da OpenCV,
e fazer três versões do mesmo filtro:

1. **serial** — 1 núcleo da CPU (linha de base);
2. **OpenMP** — vários núcleos da CPU;
3. **CUDA** — GPU NVIDIA.

Depois, comparar o tempo das versões OpenMP e CUDA conforme o tamanho da imagem
cresce (gráfico T × n).

## Código de origem

| Item     | Valor |
|----------|-------|
| Projeto  | OpenCV (módulo `ximgproc`, do repositório `opencv_contrib`) |
| Função   | `cv::ximgproc::anisotropicDiffusion(src, dst, alpha, K, niters)` |
| Versão   | 5.1.0 |
| Arquivo  | `modules/ximgproc/src/anisodiff.cpp` |
| Trecho   | parte escalar da classe `ADBody` + laço de iterações |
| Licença  | Apache 2.0 |
| Link     | https://github.com/opencv/opencv_contrib/blob/5.1.0/modules/ximgproc/src/anisodiff.cpp |

**Como o filtro funciona:** a cada iteração, cada pixel olha os seus **8
vizinhos**. Para cada vizinho calcula a diferença de cor (`delta`) e um peso
`w = exp(-(nabla/sigma)²)`, que é pequeno quando a diferença é grande (borda).
O pixel novo é `pixel + alpha × Σ(delta × w)`, arredondado para 0..255.

**Por que esse código:** cada pixel novo depende só dele e dos vizinhos na
iteração anterior. Assim, cada thread da GPU calcula 1 pixel, sem conflito
entre threads.

**Regra do professor:** um porte para GPU que já exista (o módulo CUDA ou o
kernel OpenCL da própria OpenCV) não vale como entrega; ele serve só como
referência.

## Decisões

| Decisão | Por quê |
|---|---|
| Imagens em PPM (P6), lidas por `src/imagem.c` | não depender de biblioteca nenhuma |
| Pixels em `unsigned char` (0..255), arredondados a cada iteração | igual à OpenCV (`CV_8UC3`): o resultado tem que bater pixel a pixel |
| Borda: repete o pixel da borda (`limita`) | igual ao `BORDER_REPLICATE` da OpenCV |
| Tabela de pesos com 766 posições (0 a 765) | a da OpenCV tem 765 e lê fora do vetor (ver "Achados") |
| Argumentos lidos com `strtof`/`strtol`, recusando `inf` e `nan` | lição do seminário MPI: não aceitar lixo em silêncio |
| Tempo medido = só o filtro (todas as iterações) | comparação justa; na CUDA entram também as 2 cópias da imagem |
| Saída CSV: `versao,largura,altura,niters,tempo_s` | alimenta o gráfico T × n |
| OpenMP: `parallel for` nas linhas, `schedule(static)` | linhas independentes e de custo igual; barreira implícita entre iterações |
| CUDA: 1 thread por pixel, blocos de 16 × 16 | conta independente por pixel; 256 threads por bloco |
| CUDA: tabela de pesos em memória constante | pequena, só leitura, todas as threads leem |
| CUDA: compilar com `-fmad=false` | sem isso a GPU usa FMA, o arredondamento muda e a saída deixa de ser idêntica à serial |
| Corretude: OpenMP e CUDA idênticas à serial (`cmp`), serial idêntica à OpenCV | prova que o porte e o paralelismo estão certos |

## Papéis (os mesmos do seminário MPI)

| Segmento                    | Integrante(s)                  | Entregável                                       |
|-----------------------------|--------------------------------|--------------------------------------------------|
| Gestão e planejamento       | Gabriel                        | este plano                                       |
| Arquitetura paralela        | Gabriel                        | mapa de dados: host, device e cada cópia         |
| Desenvolvimento             | Pedro Salles, Matheus, Gabriel | serial, OpenMP e CUDA no repositório             |
| Revisão de código           | Augusto (CPU), Renan (GPU)     | registro: índices, `if (i < n)`, cópias, sincronizações |
| Testes e desempenho         | João Pedro Tomaz, José Neto    | corretude e gráfico T × n (OpenMP x CUDA)        |
| Documentação e apresentação | João Pedro                     | slides e apresentação                            |

**Regra:** quem desenvolve um trecho não revisa esse trecho.

## Tarefas

| Tarefa                             | Arquivos                           | Responsável      | Revisor | Situação |
|------------------------------------|------------------------------------|------------------|---------|----------|
| Estrutura, README e Makefile       | `README.md`, `Makefile`            | Gabriel          | —       | no repositório |
| Leitura e gravação da imagem       | `src/imagem.c`, `src/imagem.h`     | Gabriel          | Augusto | no repositório |
| Medição de tempo                   | `src/tempo.c`, `src/tempo.h`       | Pedro Salles     | Augusto | no repositório (07/12) |
| Versão serial (linha de base)      | `src/aniso_serial.c`               | Pedro Salles     | Augusto | no repositório (07/12) |
| Versão OpenMP                      | `src/aniso_omp.c`                  | Matheus          | Augusto | no repositório (08/12, enviada pelo gestor) |
| Versão CUDA                        | `src/aniso_cuda.cu`                | Gabriel          | Renan   | no repositório; falta testar na GPU |
| Mapa de dados host/device          | `docs/MAPA-DE-DADOS.md`            | Gabriel          | Renan   | no repositório |
| Testes de corretude                | `tests/`, `docs/TESTES.md`         | João Pedro Tomaz | —       | scripts e modelo no repositório (07/12); falta a rodada com CUDA |
| Benchmark e gráfico T × n          | `bench/`, `docs/TESTES.md`         | José Neto        | —       | a fazer |
| Revisão de código                  | `docs/REVISOES.md`                 | Augusto, Renan   | —       | a fazer |
| Slides e roteiro                   | `slides/`                          | João Pedro       | todos   | a fazer |

## Cronograma (por fases)

Status: ☐ a fazer · ◐ em andamento · ☑ concluído

| Fase | Atividade                                       | Responsável       | Depende de | Status |
|------|-------------------------------------------------|-------------------|------------|--------|
| 0    | Escolher o código, criar o repositório e o plano | Gabriel          | —          | ☑      |
| 1    | Estrutura, README, Makefile, `imagem.*`         | Gabriel           | 0          | ☑      |
| 2    | `tempo.*` e versão serial                       | Pedro Salles      | 1          | ☑      |
| 3    | Mapa de dados host/device                       | Gabriel           | 1          | ☑      |
| 4    | Versão OpenMP                                   | Matheus           | 2          | ☑      |
| 5    | Versão CUDA (testada no Colab ou num PC com GPU) | Gabriel          | 2, 3       | ◐      |
| 6    | Testes de corretude (as 3 versões dão a mesma saída) | João Pedro Tomaz | 4, 5    | ◐      |
| 7    | Revisão do código                               | Augusto, Renan    | 4, 5       | ◐      |
| 8    | Correções apontadas em 6 e 7                    | devs              | 6, 7       | ☐      |
| 9    | Benchmark e gráfico T × n                       | José Neto         | 8          | ◐      |
| 10   | Slides                                          | João Pedro        | 3, 6, 9    | ◐      |
| 11   | Ensaio da apresentação                          | todos             | 10         | ☐      |

## Ambiente

| Onde                     | Para quê                                  |
|--------------------------|-------------------------------------------|
| VS Code + WSL (Ubuntu)   | editar; compilar e testar serial e OpenMP |
| GitHub                   | juntar o trabalho do grupo                |
| Google Colab (GPU T4) ou PC com placa NVIDIA | compilar e rodar a versão CUDA; benchmark |

**Comparação justa:** OpenMP e CUDA são medidos na **mesma máquina**.
Anotar o processador (núcleos) e a GPU usados (`results/maquina.txt`).

## Achados

- **OpenCV lê fora do vetor:** em `anisodiff.cpp`, a tabela `exptab` tem
  `255*3 = 765` posições (índices 0 a 764), mas `nabla` pode valer 765
  (pixel preto ao lado de pixel branco). Nossa tabela tem 766 posições.
- **`strtof` aceita `inf` e `nan`:** sem o `isfinite`, `K = inf` passava
  como válido. Corrigido antes de enviar a tarefa da serial.

## Pendências e decisões

- [x] Confirmar a data do seminário com o professor (08/12/2026).
- [ ] Descobrir quem do grupo tem placa NVIDIA (se ninguém tiver: Colab).
- [x] Definir os tamanhos de imagem do benchmark: N × N com N = 256, 512,
  1024, 2048 e 4096; 10 iterações; mediana de 5 repetições.
- [ ] Conferir a serial contra a OpenCV de verdade (`tests/confere_opencv.py`).
- [ ] Primeira compilação e teste da CUDA no Colab.

## Andamento

- **07/12:** escolhido o código (`anisotropicDiffusion`, OpenCV 5.1.0),
  criado o repositório `aniso-gpu` e este plano.
- **07/12:** estrutura no GitHub (README, Makefile, .gitignore) e leitura/gravação
  de PPM (`imagem.*`). Ao ler o código original, corrigido: são 8 vizinhos, os
  pixels são bytes arredondados a cada iteração, e K é uma fração (sigma = K·3·255).
- **07/12:** tarefas enviadas a todos (Pedro, Matheus, João Pedro Tomaz, José
  Neto, Augusto, Renan, João Pedro). Versão CUDA e mapa de dados no
  repositório; `Makefile` com `-fmad=false`.
- **07/12:** João Pedro Tomaz subiu os scripts de teste (`tests/`) e o modelo
  do `docs/TESTES.md`; acrescentou ao `confere_opencv.py` um aviso quando a
  imagem não pode ser lida. Pedro subiu `tempo.*` e a versão serial.
- **08/12:** Matheus ficou sem PC; o gestor subiu `src/aniso_omp.c` (Matheus)
  a partir da tarefa preparada. Com o código do GitHub + OpenMP, a bateria de
  corretude passou em **154 de 154** casos (serial e OpenMP, sem CUDA; OpenMP
  idêntica à serial com 1, 2 e 4 threads).
- **Próximo:** testar a CUDA no Colab → rodada completa dos testes com CUDA
  (Tomaz) → revisões (Augusto, Renan) → benchmark (Neto) → slides → ensaio.