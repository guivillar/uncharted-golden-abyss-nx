<div align="center">

<img src=".github/banner.svg" alt="uncharted-golden-abyss-nx" width="100%">

# Uncharted: Golden Abyss — port para Nintendo Switch

**O jogo do PS Vita rodando nativo no Switch, a 30 fps, sobre o [abyssport](https://github.com/SickSartori/abyssport)**

![Switch](https://img.shields.io/badge/Nintendo%20Switch-homebrew-e60012?style=flat-square)
![ARM64](https://img.shields.io/badge/ARM64-recompila%C3%A7%C3%A3o%20est%C3%A1tica-1f6feb?style=flat-square)
![Vulkan](https://img.shields.io/badge/Vulkan-NVK-a41e22?style=flat-square)
![Versão](https://img.shields.io/badge/vers%C3%A3o-0.13.0-d98a3d?style=flat-square)
![Licença](https://img.shields.io/badge/licen%C3%A7a-GPL--2.0--or--later-2ea44f?style=flat-square)

**Português** · [English](README.en.md)

[Estado](#estado) · [Desempenho](#desempenho) · [Instalação](#instalação) · [Controles](#controles) · [Opções](#opções) · [Compilar](#compilar) · [Regras](#regras-deste-repositório) · [Créditos](#créditos)

</div>

> [!IMPORTANT]
> **O jogo não está aqui, nem um `.nro` pronto.** O executável é feito a partir do código do jogo, então cada um monta
> o seu, com a própria cópia. As releases trazem só o código do port.

> [!NOTE]
> **Feito com inteligência artificial.** O código deste port, os scripts e a documentação foram escritos com o
> [Claude Code](https://claude.com/claude-code), da Anthropic. O dono do repositório definiu os objetivos e testou cada
> versão no console. O abyssport e os outros projetos usados são dos seus autores: veja os [Créditos](#créditos).

## O que é

O abyssport transforma o executável do Vita em código C e o roda no Windows. Este projeto leva o mesmo código ao Switch:
compila tudo para o ARM64 do console e fornece o que faltava lá, como memória, threads, vídeo, som, controle e toque.
Não há emulação de CPU. O vídeo usa a GPU do SDL3 sobre o NVK, o driver Vulkan do Mesa.

## Estado

| | |
|---|---|
| Início, menus e vídeos | funcionam |
| Prólogo, com tiroteio | jogado no console, sem defeitos visuais, a 30 fps |
| Resto da campanha | **ainda não testado** |
| Som, controle e toque | funcionam |
| Saves e opções | gravados no cartão |
| Toque traseiro, giroscópio e câmera do Vita | sem equivalente próprio no Switch: veja [Controles](#controles) |

Versão do jogo: **1.00 americana, PCSA00029**. Testado em um Switch Mariko, no firmware 18.1.0, **com overclock**.

## Desempenho

Medido no console, com CPU a 2499 MHz, GPU a 1075 MHz e memória a 1600 MHz. **Sem overclock não foi medido.**

| Cena | Primeira versão jogável (0.4) | Atual (0.13), em alta resolução |
|---|---|---|
| Começo do nível | cerca de 4 fps, sem overclock | 30 fps |
| Tiroteio | — | 30 fps |
| Entrada dos primeiros NPCs | — | uma queda breve, para cerca de 26 fps |

### Perfil de overclock

| | CPU | GPU | Memória |
|---|---|---|---|
| Portátil e TV | 2499 MHz | 1075 MHz | 1600 MHz |

É o perfil usado em todos os testes a partir da 0.5, no 4IFIR (`sdmc:/config/4IFIR/config.ini`):

```ini
[05968960AC494000]
handheld_cpu=2499
handheld_gpu=1075
handheld_mem=1600
docked_cpu=2499
docked_gpu=1075
docked_mem=1600
```

O número entre colchetes é o ID do atalho na HOME. Confira o seu na linha `nx: title` do `log.txt`: ele muda conforme o
caminho do `.nro`. Esses clocks são de um Switch Mariko e estão acima dos de fábrica; use por sua conta e risco.

Como se chegou aos 30 fps: [docs/PERFORMANCE.md](docs/PERFORMANCE.md).

## Instalação

1. Prepare o jogo no PC com o abyssport e monte o `uncharted-nx.nro`: [docs/BUILDING.md](docs/BUILDING.md).
2. Copie para o cartão SD:

```
sdmc:/switch/uncharted-nx/
├── uncharted-nx.nro    feito por você
├── *.img               os módulos do jogo (pasta recomp do abyssport)
├── shaders.txt         vem com o abyssport (pasta files)
├── fs/app0/            os arquivos do jogo
├── savedata/           os saves
├── settings.ini        as opções
└── log.txt             o registro da última partida
```

A pasta e o `.nro` continuam se chamando `uncharted-nx`: o programa procura os arquivos nesse caminho.

3. Abra por um **atalho na HOME** (o sphaira cria), não pelo Álbum: no modo applet a memória não basta.

## Controles

| Switch | No jogo | | Switch | No jogo |
|---|---|---|---|---|
| **B** | ✕ | | **ZL** | L (mirar) |
| **A** | ○ (cobertura, rolar) | | **ZR** | R (atirar) |
| **Y** | □ | | **+** | Start (pausa) |
| **X** | △ | | **−** | Select |
| **L3 + R3** | liga e desliga a alta resolução | | | |

- **Toque:** a tela do Switch faz o papel da tela do Vita. Nos menus o direcional também anda e **B** confirma.
- **Gestos rápidos:** nas setas de luta e escalada, um toque do analógico direito para o lado pedido também deve valer.
  Esse atalho vem do abyssport e não foi testado aqui.
- **Inclinar:** o port não lê o giroscópio; o analógico esquerdo faz a inclinação.

Mais em [docs/USER_GUIDE.md](docs/USER_GUIDE.md).

## Opções

Ficam em `settings.ini`, na pasta do port:

| Opção | O que faz | Usado aqui |
|---|---|---|
| `full_res_world` | mundo em 1440x408 (1) ou 720x408 (0) | 1 |
| `post_aa` | suaviza os contornos (FXAA) | 1 |
| `shadow_filter` | sombras suaves | 1 |
| `tex_soft` | maciez das texturas, de 0 a 3 | 0.6 (padrão) |
| `osd` | fps na tela | 1 |

## Problemas conhecidos

- Só o prólogo foi jogado: um capítulo adiante pode travar ou desenhar errado.
- Queda breve de fps quando os primeiros NPCs carregam.
- A tela é sempre desenhada em 1280x720, também na TV.
- O menu de opções do abyssport dentro do jogo não existe aqui: as opções ficam no `settings.ini`.

## Compilar

No Windows, com o Docker aberto e o driver Vulkan em `work\libvulkan.a`:

```bat
build.cmd "C:\caminho\PCSA00029\recomp"
```

O passo a passo está em [docs/BUILDING.md](docs/BUILDING.md).

## Documentação

| | |
|---|---|
| [CHANGELOG.md](CHANGELOG.md) | as 13 versões, do primeiro teste aos 30 fps |
| [docs/BUILDING.md](docs/BUILDING.md) | preparar o jogo, montar e copiar para o cartão |
| [docs/USER_GUIDE.md](docs/USER_GUIDE.md) | opções, controles, registros e o que fazer se algo falhar |
| [docs/PERFORMANCE.md](docs/PERFORMANCE.md) | o que limitava e o que foi feito |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | como o port funciona |
| [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) | projetos usados e licenças |

## Regras deste repositório

- Nada do jogo entra: nem arquivos, nem código gerado dele, nem shaders, nem `.nro`. O `.gitignore` barra os principais.
- Nada de chaves, licenças ou firmware.
- `platform/nx/hot_functions.txt` tem só nomes de funções, sem código.
- Todo número de desempenho é medido no console, com os clocks informados.

## Créditos

- **[abyssport](https://github.com/SickSartori/abyssport)**, de SickSartori: o recompilador e o runtime. Sem ele este port não existiria.
- **[Project Nativ](https://github.com/TheLostPantheon/nativ)** e **[Vita3K](https://github.com/Vita3K/Vita3K)**: código adaptado pelo abyssport.
- **[SDL](https://github.com/libsdl-org/SDL)**: janela, som, entrada e GPU.
- **[Mesa / NVK](https://docs.mesa3d.org/drivers/nvk.html)**, na versão para Switch de **[danfromtico](https://github.com/danfromtico/mesa-switch)** e NaGaa95.
- **[bevy-horizon](https://github.com/JohnUzoka/bevy-horizon)**: a receita usada para compilar o driver.
- **[gtav-nx](https://github.com/LoLrD/gtav-nx)**: a entrada de exceções usada na captura de falhas de memória.
- **[devkitPro](https://devkitpro.org/)**: devkitA64 e libnx.
- **[gow-collection-nx](https://github.com/gerisson1996/gow-collection-nx)**: referência para a organização desta documentação.

## Aviso legal

Projeto de fã, não oficial e sem fins comerciais, sem ligação com a Sony Interactive Entertainment, a Bend Studio, a
Naughty Dog ou a Nintendo. As marcas são dos seus donos. Use a sua própria cópia e não compartilhe os arquivos do jogo
nem o `.nro` montado.

Código sob a [GPL 2.0 ou posterior](LICENSE), a mesma do abyssport; as exceções estão em
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
