# Planejamento — aniso-gpu (Seminário GPU, GSI059)

**Disciplina:** Programação Paralela — prof. Gilberto Nakamura
**Tema:** portar para GPU o filtro de difusão anisotrópica (Perona-Malik) da OpenCV
**Gestor:** Gabriel
**Data do seminário:** _(confirmar com o professor)_
**Última atualização:** 07/12/2026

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
| Arquivo  | `modules/ximgproc/src/anisodiff.cpp` _(conferir)_ |
| Licença  | Apache 2.0 |
| Docs     | https://docs.opencv.org/5.1.0/df/d2d/group__ximgproc.html |

**Por que esse código:** cada pixel novo depende só dele e dos 4 vizinhos na
iteração anterior. Assim, cada thread da GPU calcula 1 pixel, sem conflito
entre threads.

**Regra do professor:** um porte para GPU que já exista (por exemplo, o módulo
CUDA da OpenCV) não vale como entrega; ele serve só como referência.

## Papéis (os mesmos do seminário MPI)

| Segmento                    | Integrante(s)                  | Entregável                                       |
|-----------------------------|--------------------------------|--------------------------------------------------|
| Gestão e planejamento       | Gabriel                        | este plano                                       |
| Arquitetura paralela        | Gabriel                        | mapa de dados: host, device e cada cópia         |
| Desenvolvimento             | Pedro Salles, Matheus, Gabriel | serial, OpenMP e CUDA no repositório             |
| Revisão de código           | Renan, Augusto                 | registro: índices, `if (i < n)`, cópias, sincronizações |
| Testes e desempenho         | João Pedro Tomaz, José Neto    | corretude e gráfico T × n (OpenMP x CUDA)        |
| Documentação e apresentação | João Pedro                     | slides e apresentação                            |

**Regra:** quem desenvolve um trecho não revisa esse trecho.

## Tarefas

| Tarefa                             | Arquivos                           | Responsável      | Revisor |
|------------------------------------|------------------------------------|------------------|---------|
| Estrutura, README e Makefile       | `README.md`, `Makefile`            | Gabriel          | —       |
| Leitura e gravação da imagem       | `src/imagem.c`, `src/imagem.h`     | Gabriel          | Augusto |
| Medição de tempo                   | `src/tempo.c`, `src/tempo.h`       | Pedro Salles     | Augusto |
| Versão serial (linha de base)      | `src/aniso_serial.c`               | Pedro Salles     | Augusto |
| Versão OpenMP                      | `src/aniso_omp.c`                  | Matheus          | Augusto |
| Versão CUDA                        | `src/aniso_cuda.cu`                | Gabriel          | Renan   |
| Mapa de dados host/device          | `docs/MAPA-DE-DADOS.md`            | Gabriel          | Renan   |
| Testes de corretude                | `tests/`, `docs/TESTES.md`         | João Pedro Tomaz | —       |
| Benchmark e gráfico T × n          | `bench/`, `docs/TESTES.md`         | José Neto        | —       |
| Revisão de código                  | `docs/REVISOES.md`                 | Renan, Augusto   | —       |
| Slides e roteiro                   | `slides/`                          | João Pedro       | todos   |

## Cronograma (por fases)

Status: ☐ a fazer · ◐ em andamento · ☑ concluído

| Fase | Atividade                                       | Responsável       | Depende de | Status |
|------|-------------------------------------------------|-------------------|------------|--------|
| 0    | Escolher o código, criar o repositório e o plano | Gabriel          | —          | ◐      |
| 1    | Estrutura, README, Makefile, `imagem.*`         | Gabriel           | 0          | ☐      |
| 2    | `tempo.*` e versão serial                       | Pedro Salles      | 1          | ☐      |
| 3    | Mapa de dados host/device                       | Gabriel           | 1          | ☐      |
| 4    | Versão OpenMP                                   | Matheus           | 2          | ☐      |
| 5    | Versão CUDA (testada no Colab ou num PC com GPU) | Gabriel          | 2, 3       | ☐      |
| 6    | Testes de corretude (as 3 versões dão a mesma saída) | João Pedro Tomaz | 4, 5    | ☐      |
| 7    | Revisão do código                               | Renan, Augusto    | 4, 5       | ☐      |
| 8    | Correções apontadas em 6 e 7                    | devs              | 6, 7       | ☐      |
| 9    | Benchmark e gráfico T × n                       | José Neto         | 8          | ☐      |
| 10   | Slides                                          | João Pedro        | 3, 6, 9    | ☐      |
| 11   | Ensaio da apresentação                          | todos             | 10         | ☐      |

## Ambiente

| Onde                     | Para quê                                  |
|--------------------------|-------------------------------------------|
| VS Code + WSL (Ubuntu)   | editar; compilar e testar serial e OpenMP |
| GitHub                   | juntar o trabalho do grupo                |
| Google Colab (GPU T4) ou PC com placa NVIDIA | compilar e rodar a versão CUDA; benchmark |

**Comparação justa:** OpenMP e CUDA são medidos na **mesma máquina**.
Anotar o processador (núcleos) e a GPU usados.

## Pendências e decisões

- [ ] Confirmar a data do seminário com o professor.
- [ ] Descobrir quem do grupo tem placa NVIDIA (se ninguém tiver: Colab).
- [ ] Definir os tamanhos de imagem do benchmark (n).

## Andamento

- **07/12:** escolhido o código (`anisotropicDiffusion`, OpenCV 5.1.0),
  criado o repositório `aniso-gpu` e este plano.