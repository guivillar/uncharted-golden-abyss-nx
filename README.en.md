<div align="center">

<img src=".github/banner.svg" alt="uncharted-golden-abyss-nx" width="100%">

# Uncharted: Golden Abyss — Nintendo Switch port

**The PS Vita game running natively on the Switch at 30 fps, built on [abyssport](https://github.com/SickSartori/abyssport)**

![Switch](https://img.shields.io/badge/Nintendo%20Switch-homebrew-e60012?style=flat-square)
![ARM64](https://img.shields.io/badge/ARM64-static%20recompilation-1f6feb?style=flat-square)
![Vulkan](https://img.shields.io/badge/Vulkan-NVK-a41e22?style=flat-square)
![Version](https://img.shields.io/badge/version-0.13.0-d98a3d?style=flat-square)
![License](https://img.shields.io/badge/license-GPL--2.0--or--later-2ea44f?style=flat-square)

[Português](README.md) · **English**

[Status](#status) · [Performance](#performance) · [Installation](#installation) · [Controls](#controls) · [Settings](#settings) · [Building](#building) · [Rules](#rules-of-this-repository) · [Credits](#credits)

</div>

> [!IMPORTANT]
> **The game is not here, and neither is a ready-made `.nro`.** The executable is made from the game's code, so everyone
> builds their own from their own copy. The releases hold only the port's source code.

> [!NOTE]
> **Made with artificial intelligence.** This port's code, scripts and documentation were written with
> [Claude Code](https://claude.com/claude-code), by Anthropic. The repository's owner set the goals and tested each
> version on the console. abyssport and the other projects used belong to their authors: see [Credits](#credits).

## What it is

abyssport turns the Vita executable into C code and runs it on Windows. This project takes the same code to the Switch: it
compiles everything for the console's ARM64 and supplies what was missing there, such as memory, threads, video, sound,
controller and touch. There is no CPU emulation. Video uses SDL3's GPU API on top of NVK, Mesa's Vulkan driver.

## Status

| | |
|---|---|
| Startup, menus and videos | working |
| Prologue, shootout included | played on the console, no visual glitches, at 30 fps |
| Rest of the campaign | **not tested yet** |
| Sound, controller and touch | working |
| Saves and settings | stored on the SD card |
| The Vita's rear touch pad, gyroscope and camera | no equivalent of their own on the Switch: see [Controls](#controls) |

Game version: **1.00, US release, PCSA00029**. Tested on a Mariko Switch, firmware 18.1.0, **overclocked**.

## Performance

Measured on the console with the CPU at 2499 MHz, the GPU at 1075 MHz and memory at 1600 MHz. **Stock clocks have not been measured.**

| Scene | First playable version (0.4) | Current (0.13), high resolution |
|---|---|---|
| Start of the level | about 4 fps, not overclocked | 30 fps |
| Shootout | — | 30 fps |
| First NPCs appearing | — | one short dip, to about 26 fps |

### Overclock profile

| | CPU | GPU | Memory |
|---|---|---|---|
| Handheld and TV | 2499 MHz | 1075 MHz | 1600 MHz |

This is the profile used in every test from 0.5 on, with 4IFIR (`sdmc:/config/4IFIR/config.ini`):

```ini
[05968960AC494000]
handheld_cpu=2499
handheld_gpu=1075
handheld_mem=1600
docked_cpu=2499
docked_gpu=1075
docked_mem=1600
```

The number in brackets is the ID of the HOME menu shortcut. Check yours on the `nx: title` line of `log.txt`: it changes with
the path of the `.nro`. These clocks are for a Mariko Switch and are above stock; use them at your own risk.

How it got to 30 fps: [docs/PERFORMANCE.en.md](docs/PERFORMANCE.en.md).

## Installation

1. Prepare the game on a PC with abyssport and build `uncharted-nx.nro`: [docs/BUILDING.en.md](docs/BUILDING.en.md).
2. Copy to the SD card:

```
sdmc:/switch/uncharted-nx/
├── uncharted-nx.nro    built by you
├── *.img               the game's modules (abyssport's recomp folder)
├── shaders.txt         comes with abyssport (files folder)
├── fs/app0/            the game's files
├── savedata/           saves
├── settings.ini        settings
└── log.txt             log of the last session
```

The folder and the `.nro` are still named `uncharted-nx`: the program looks for its files at that path.

3. Start it from a **HOME menu shortcut** (sphaira can make one), not from the Album: applet mode does not give it enough
   memory.

## Controls

| Switch | In game | | Switch | In game |
|---|---|---|---|---|
| **B** | ✕ | | **ZL** | L (aim) |
| **A** | ○ (cover, roll) | | **ZR** | R (fire) |
| **Y** | □ | | **+** | Start (pause) |
| **X** | △ | | **−** | Select |
| **L3 + R3** | turns high resolution on and off | | | |

- **Touch:** the Switch's screen stands in for the Vita's. In menus the D-pad also moves and **B** confirms.
- **Swipes:** for the arrows in fights and climbs, a flick of the right stick that way should also work. This comes from
  abyssport and has not been tested here.
- **Tilting:** the port does not read the gyroscope; the left stick does the tilting.

More in [docs/USER_GUIDE.en.md](docs/USER_GUIDE.en.md).

## Settings

They are in `settings.ini`, in the port's folder:

| Setting | What it does | Used here |
|---|---|---|
| `full_res_world` | draws the world at 1440x408 (1) or 720x408 (0) | 1 |
| `post_aa` | smooths edges (FXAA) | 1 |
| `shadow_filter` | soft shadows | 1 |
| `tex_soft` | texture softness, 0 to 3 | 0.6 (default) |
| `osd` | fps on screen | 1 |

## Known problems

- Only the prologue has been played: a later chapter may crash or draw wrong.
- A short fps dip when the first NPCs load.
- The picture is always drawn at 1280x720, on a TV too.
- abyssport's in-game settings menu does not exist here: the settings are in `settings.ini`.

## Building

On Windows, with Docker running and the Vulkan driver at `work\libvulkan.a`:

```bat
build.cmd "C:\path\to\PCSA00029\recomp"
```

The full steps are in [docs/BUILDING.en.md](docs/BUILDING.en.md).

## Documentation

| | |
|---|---|
| [CHANGELOG.en.md](CHANGELOG.en.md) | the 13 versions, from the first test to 30 fps |
| [docs/BUILDING.en.md](docs/BUILDING.en.md) | preparing the game, building and copying to the card |
| [docs/USER_GUIDE.en.md](docs/USER_GUIDE.en.md) | settings, controls, logs and what to do if something fails |
| [docs/PERFORMANCE.en.md](docs/PERFORMANCE.en.md) | what the limits were and what was done |
| [docs/ARCHITECTURE.en.md](docs/ARCHITECTURE.en.md) | how the port works |
| [THIRD_PARTY_NOTICES.en.md](THIRD_PARTY_NOTICES.en.md) | projects used and their licenses |

## Rules of this repository

- Nothing from the game goes in: no files, no code generated from it, no shaders, no `.nro`. `.gitignore` blocks the main ones.
- No keys, licenses or firmware.
- `platform/nx/hot_functions.txt` holds only function names, no code.
- Every performance figure is measured on the console, with the clocks stated.

## Credits

- **[abyssport](https://github.com/SickSartori/abyssport)**, by SickSartori: the recompiler and the runtime. This port would not exist without it.
- **[Project Nativ](https://github.com/TheLostPantheon/nativ)** and **[Vita3K](https://github.com/Vita3K/Vita3K)**: code adapted by abyssport.
- **[SDL](https://github.com/libsdl-org/SDL)**: window, sound, input and GPU.
- **[Mesa / NVK](https://docs.mesa3d.org/drivers/nvk.html)**, in the Switch version by **[danfromtico](https://github.com/danfromtico/mesa-switch)** and NaGaa95.
- **[bevy-horizon](https://github.com/JohnUzoka/bevy-horizon)**: the recipe used to build the driver.
- **[gtav-nx](https://github.com/LoLrD/gtav-nx)**: the exception entry used to catch memory faults.
- **[devkitPro](https://devkitpro.org/)**: devkitA64 and libnx.
- **[gow-collection-nx](https://github.com/gerisson1996/gow-collection-nx)**: reference for how this documentation is organised.

## Legal notice

An unofficial, non-commercial fan project, not affiliated with Sony Interactive Entertainment, Bend Studio, Naughty Dog or
Nintendo. Trademarks belong to their owners. Use your own copy, and do not share the game's files or the `.nro` you build.

Code under the [GPL 2.0 or later](LICENSE), the same as abyssport; the exceptions are in
[THIRD_PARTY_NOTICES.en.md](THIRD_PARTY_NOTICES.en.md).
