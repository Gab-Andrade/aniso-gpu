# aniso-gpu — difusão anisotrópica em CPU e GPU

Seminário GPU de Programação Paralela (GSI059) — prof. Gilberto Nakamura.

Porta para a GPU o filtro de difusão anisotrópica (Perona-Malik) da OpenCV,
`cv::ximgproc::anisotropicDiffusion` (opencv_contrib, versão 5.1.0), em três
versões: **serial**, **OpenMP** e **CUDA**. Depois compara o tempo de OpenMP e
CUDA conforme o tamanho da imagem cresce (gráfico T × n).

O filtro tira o ruído da imagem sem borrar as bordas. A cada iteração, cada
pixel novo depende só dele e dos seus **8 vizinhos** na imagem anterior — por
isso cada thread da GPU calcula 1 pixel.

## Estrutura e responsáveis

| Arquivo                                   | Responsável                 | Revisor |
|-------------------------------------------|-----------------------------|---------|
| `docs/PLANEJAMENTO.md`                    | Gabriel                     | —       |
| `docs/MAPA-DE-DADOS.md`                   | Gabriel                     | Renan   |
| `README.md`, `Makefile`                   | Gabriel                     | —       |
| `src/imagem.c`, `src/imagem.h`            | Gabriel                     | Augusto |
| `src/tempo.c`, `src/tempo.h`              | Pedro Salles                | Augusto |
| `src/aniso_serial.c`                      | Pedro Salles                | Augusto |
| `src/aniso_omp.c`                         | Matheus                     | Augusto |
| `src/aniso_cuda.cu`                       | Gabriel                     | Renan   |
| `tests/`                                  | João Pedro Tomaz            | —       |
| `bench/`                                  | José Neto                   | —       |
| `docs/TESTES.md`                          | João Pedro Tomaz, José Neto | —       |
| `docs/REVISOES.md`                        | Renan, Augusto              | —       |
| `slides/`                                 | João Pedro                  | todos   |

## Como colaborar
1. Clone o repositório:
   `git clone https://github.com/Gab-Andrade/aniso-gpu`
2. Edite **só os seus arquivos** (tabela acima).
3. Faça o commit e o push:
   `git add <arquivo>` → `git commit -m "mensagem"` → `git push`

## Como compilar

**Serial e OpenMP** (Ubuntu/WSL, qualquer PC):

    sudo apt install build-essential
    make            # gera aniso_serial e aniso_omp

**CUDA** (precisa de placa NVIDIA + CUDA Toolkit, ou o Google Colab):

    make cuda       # gera aniso_cuda

## Como usar

    ./aniso_serial entrada.ppm saida.ppm <alpha> <K> <niters>

| Parâmetro | O que é                                                      | Exemplo |
|-----------|--------------------------------------------------------------|---------|
| `alpha`   | passo de cada iteração (> 0; com 8 vizinhos, até ~0,125)     | `0.1`   |
| `K`       | sensibilidade às bordas: sigma = K·3·255 (típico 0,01 a 0,1) | `0.02`  |
| `niters`  | número de iterações (0 = devolve a imagem igual)             | `20`    |

Cada programa imprime uma linha CSV: `versao,largura,altura,niters,tempo_s`.
O tempo medido é só o do filtro (todas as iterações), sem ler e gravar arquivo.

As imagens são **PPM (P6)**: RGB, 8 bits por canal. Para converter:

    python3 -c "from PIL import Image; Image.open('foto.jpg').convert('RGB').save('foto.ppm')"
    python3 -c "from PIL import Image; Image.open('saida.ppm').save('saida.png')"

## Rodar a versão CUDA no Google Colab
1. *Ambiente de execução → Alterar o tipo de ambiente → T4 GPU*.
2. Numa célula:

       !nvidia-smi
       !git clone https://github.com/Gab-Andrade/aniso-gpu
       %cd aniso-gpu
       !make all cuda

3. Os arquivos do Colab somem ao fechar: baixe os resultados antes.

## Fonte
OpenCV — `opencv_contrib`, módulo `ximgproc`, arquivo
`modules/ximgproc/src/anisodiff.cpp`, função `anisotropicDiffusion`,
versão 5.1.0 (licença Apache 2.0).
https://github.com/opencv/opencv_contrib/blob/5.1.0/modules/ximgproc/src/anisodiff.cpp

## Declaração de uso de IA
Parte do código e dos documentos foi produzida com auxílio do Claude
(Anthropic), usado como tutor. Todo o código foi lido, testado e revisado
pelos integrantes do grupo; as revisões estão em `docs/REVISOES.md`.