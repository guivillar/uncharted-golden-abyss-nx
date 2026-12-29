# Building the port

[Português](BUILDING.md) · **English**

The result contains your game's code. **It is for your own use only.**

## What you need

- Windows with [Docker](https://docs.docker.com/get-started/get-docker/) and about 15 GB free.
- Your copy of the game, version 1.00, **PCSA00029**, with its `work.bin` license.
- The PS Vita 3.74 update (`PSVUPDAT.PUP`), from Sony's website.
- [abyssport](https://github.com/SickSartori/abyssport). The test used 0.1.3 to prepare the game; the runtime here starts
  from revision `7280951`, of 0.1.4.

## 1. Prepare the game

Open `abyssport.exe`, point it to your copy's folder and to `PSVUPDAT.PUP`, and choose **Prepare**. At the end, the folder
`game\library\decrypted\PCSA00029` has:

| Folder | What it is |
|---|---|
| `recomp\` | the game in C (`game*.c`, `mod_*.c`) and the modules (`*.img`) |
| `app0\` | the game's files |

Play a little on the PC first: if it does not run there, it will not run on the Switch.

## 2. Get this repository

`scripts/setup.sh` downloads abyssport and SDL at the right revisions and applies the patches. `build.cmd` already calls it.

## 3. Vulkan driver

The port links NVK into the executable. The version used is
[danfromtico/mesa-switch](https://github.com/danfromtico/mesa-switch), revision `606441c` (Mesa 26.2.4), built with
`scripts/build_nvk.sh` from [bevy-horizon](https://github.com/JohnUzoka/bevy-horizon), revision `3eac779`. Follow the
instructions there and copy the result to `work\libvulkan.a`.

To make the executable smaller, remove the debug symbols:

```bash
aarch64-none-elf-strip -g libvulkan.a
```

## 4. Build

```bat
build.cmd "C:\path\to\game\library\decrypted\PCSA00029\recomp"
```

It compiles the game first, which is the slow part, then the runtime and SDL. If it stops, the same command goes on from
where it was. The result is `out\uncharted-nx.nro`.

The scripts' messages are in Portuguese: `ok` means compiled, `FALHA` means failed, and `falta` means something is missing.

## 5. Copy to the card

Into `sdmc:/switch/uncharted-nx/`:

| From | To |
|---|---|
| `out\uncharted-nx.nro` | the port's folder |
| `recomp\*.img` | the port's folder |
| `app0\` | `fs\app0\` |
| abyssport's `files\shaders.txt` | the port's folder |

Also create an empty `savedata` folder. Then make the HOME menu shortcut.

## When changing the code

- The sources are in `work/abyssport` and `work/sdl`. To remake a patch:
  `git -C work/abyssport diff > patches/0001-abyssport-switch.patch`.
- If you change `platform/rt/rt.h`, delete `work/game-obj`: the whole game uses that file.
- `platform/nx/exc_switch.c` comes from `tools/gen_exc.py`, with code from gtav-nx.
- `platform/nx/include/view_baked.inc` is `view_baked.frag`, compiled and converted with `tools/spv2inc.py`.
