# Como funciona

**Português** · [English](ARCHITECTURE.en.md)

```
código do jogo em C (gerado no seu PC)
        │  platform/rt/rt.h
runtime do abyssport: kernel, arquivos, som e GXM do Vita     patches/0001
        │
SDL3: janela, GPU, som, controle, toque                       patches/0002 + platform/nx/sdlsrc
        │
NVK (Vulkan) e libnx                                          platform/nx
```

## Pastas

| Pasta | O que tem |
|---|---|
| `patches/` | as mudanças sobre o abyssport e o SDL |
| `platform/nx/` | a parte do Switch |
| `platform/rt/` | o cabeçalho que o código do jogo usa |
| `scripts/` | a montagem |
| `tools/` | geradores e leitores dos registros |

## Memória

O jogo enxerga 4 GiB de endereços. Só o que é usado ganha memória de verdade, em blocos de 2 MiB, como *process code
memory*: é o tipo em que o sistema deixa trocar a proteção das páginas. Com isso o port sabe quais texturas o jogo
alterou e só relê essas (`platform_switch.c`).

## Falhas de memória

A escrita em uma página protegida gera uma exceção. `exc_switch.c` guarda o estado da thread, libera a página e devolve
a execução ao ponto em que parou.

## Threads

- A do **jogo** coloca cada desenho em uma fila e segue em frente.
- A de **desenho** traduz a fila para a GPU.
- A de **exibição** espera o quadro ficar pronto e o mostra.

O driver é escrito em parte em Rust e usa o registrador `TPIDR_EL0`, que a libnx deixa em zero: cada thread o ajusta ao
nascer.

## Vídeo

O abyssport traduz os shaders do Vita para SPIR-V, e o driver os compila no console, com cache no cartão. Os passes que
releem uma imagem em outro formato usam uma versão própria (`view_baked.frag`), com os números de cada passe
gravados como constantes.

## Entrada

O controle aparece para o SDL como um gamepad virtual, e a tela, como dedos. O som sai pelo `audout`.
