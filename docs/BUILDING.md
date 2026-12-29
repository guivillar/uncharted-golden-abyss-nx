# Montar o port

**Português** · [English](BUILDING.en.md)

O resultado contém o código do seu jogo. **É só para uso próprio.**

## O que é preciso

- Windows com [Docker](https://docs.docker.com/get-started/get-docker/) e cerca de 15 GB livres.
- A sua cópia do jogo, versão 1.00, **PCSA00029**, com a licença `work.bin`.
- A atualização 3.74 do PS Vita (`PSVUPDAT.PUP`), do site da Sony.
- O [abyssport](https://github.com/SickSartori/abyssport). O teste usou o 0.1.3 para preparar o jogo; o runtime daqui
  parte da revisão `7280951`, da 0.1.4.

## 1. Preparar o jogo

Abra o `abyssport.exe`, indique a pasta da sua cópia e o `PSVUPDAT.PUP` e escolha **Prepare**. No fim, a pasta
`game\library\decrypted\PCSA00029` tem:

| Pasta | O que é |
|---|---|
| `recomp\` | o jogo em C (`game*.c`, `mod_*.c`) e os módulos (`*.img`) |
| `app0\` | os arquivos do jogo |

Vale jogar um pouco no PC antes: se não roda lá, não vai rodar no Switch.

## 2. Baixar este repositório

`scripts/setup.sh` baixa o abyssport e o SDL nas revisões certas e aplica os patches. O `build.cmd` já o chama.

## 3. Driver Vulkan

O port liga o NVK dentro do executável. A versão usada é a de
[danfromtico/mesa-switch](https://github.com/danfromtico/mesa-switch), revisão `606441c` (Mesa 26.2.4), compilada com
`scripts/build_nvk.sh` do [bevy-horizon](https://github.com/JohnUzoka/bevy-horizon), revisão `3eac779`. Siga as instruções de lá e
copie o resultado para `work\libvulkan.a`.

Para deixar o executável menor, tire os símbolos de depuração:

```bash
aarch64-none-elf-strip -g libvulkan.a
```

## 4. Montar

```bat
build.cmd "C:\caminho\game\library\decrypted\PCSA00029\recomp"
```

Primeiro compila o jogo, que é a parte demorada, e depois o runtime e o SDL. Se parar, o mesmo comando continua de onde
estava. O resultado é `out\uncharted-nx.nro`.

## 5. Copiar para o cartão

Em `sdmc:/switch/uncharted-nx/`:

| De | Para |
|---|---|
| `out\uncharted-nx.nro` | a pasta do port |
| `recomp\*.img` | a pasta do port |
| `app0\` | `fs\app0\` |
| `files\shaders.txt`, do abyssport | a pasta do port |

Crie também uma pasta vazia `savedata`. Depois faça o atalho na HOME.

## Ao mudar o código

- As fontes ficam em `work/abyssport` e `work/sdl`. Para refazer um patch:
  `git -C work/abyssport diff > patches/0001-abyssport-switch.patch`.
- Se mudar `platform/rt/rt.h`, apague `work/game-obj`: o jogo inteiro usa esse arquivo.
- `platform/nx/exc_switch.c` vem de `tools/gen_exc.py`, com o código do gtav-nx.
- `platform/nx/include/view_baked.inc` é o `view_baked.frag` compilado e convertido com `tools/spv2inc.py`.
