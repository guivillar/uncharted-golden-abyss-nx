# Desempenho

**Português** · [English](PERFORMANCE.en.md)

Medições no console, com overclock (CPU 2499 MHz, GPU 1075 MHz, memória 1600 MHz), salvo onde indicado. A meta era 30 fps, o ritmo
original do jogo.

| Versão | O que limitava | O que mudou | Resultado |
|---|---|---|---|
| 0.4 | texturas conferidas inteiras a cada quadro | — | 4 a 6 fps, sem overclock |
| 0.6 | proteção de memória recusada pelo sistema | chamada de sistema certa para páginas graváveis | 14 fps no nível, 20 no menu |
| 0.7 | mais da metade da GPU em passes de conversão | números fixados no shader | 14 a 17 fps na cena aberta, 41 no menu |
| 0.9 | thread do jogo, 65 ms por quadro | desenho em outra thread e código do jogo mais enxuto | 23 fps na cena aberta; thread do jogo em 16 ms |
| 0.10 | thread de desenho, 25 ms | vértices fixos na GPU, menos comparações | 24 a 27 fps no início do tiroteio |
| 0.11 | poucos shaders de pixel muito caros | meia precisão sem conversões repetidas | quase sempre 30 fps; GPU em cerca de 17 ms |
| 0.12 | — | FXAA, sombras suaves, alta resolução | mínimo de 25 fps no tiroteio |
| 0.13 | jogo e desenho rodavam um depois do outro | a espera foi para a thread de exibição | **30 fps em alta resolução** |

## O que ficou de lição

- **Medir antes de mexer.** O limite trocou de lugar cinco vezes: texturas, GPU, thread do jogo, thread de desenho, GPU.
- **Duas threads só ajudam se nenhuma esperar a outra.** Na 0.12, cada uma levava 20 ms, mas em sequência somavam 40.
- **O código gerado importa.** Só o cabeçalho do runtime (`platform/rt/rt.h`) tirou 31 MB de instruções.

## Como medir

1. Jogue a cena e feche o jogo pela HOME.
2. `python tools/log_draws.py log.txt` mostra o tempo de GPU de cada desenho.
3. Gere os símbolos na mesma pasta do `prof.bin`, com `aarch64-none-elf-nm uncharted-nx.elf > sym.txt`, e rode
   `python tools/prof_where.py <pasta> <início> <fim> <thread>`. O `.elf` precisa ser o da mesma versão.

## O que ainda dá para melhorar

- A queda quando os primeiros NPCs carregam, limitada pela thread de desenho.
- Medir sem overclock.
