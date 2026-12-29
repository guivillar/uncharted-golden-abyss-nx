# Performance

[Português](PERFORMANCE.md) · **English**

Measured on the console, overclocked (CPU 2499 MHz, GPU 1075 MHz, memory 1600 MHz) unless stated otherwise. The goal was 30 fps, the game's
original pace.

| Version | What was the limit | What changed | Result |
|---|---|---|---|
| 0.4 | textures checked in full every frame | — | 4 to 6 fps, not overclocked |
| 0.6 | memory protection refused by the system | the right system call for writable pages | 14 fps in the level, 20 in the menu |
| 0.7 | over half of the GPU time in conversion passes | numbers fixed in the shader | 14 to 17 fps in the open scene, 41 in the menu |
| 0.9 | the game's thread, 65 ms a frame | drawing on another thread and leaner game code | 23 fps in the open scene; game thread at 16 ms |
| 0.10 | the drawing thread, 25 ms | static vertices on the GPU, fewer comparisons | 24 to 27 fps at the start of the shootout |
| 0.11 | a few very expensive pixel shaders | half precision without repeated conversions | almost always 30 fps; GPU at about 17 ms |
| 0.12 | — | FXAA, soft shadows, high resolution | a minimum of 25 fps in the shootout |
| 0.13 | game and drawing ran one after the other | the wait moved to the display thread | **30 fps at high resolution** |

## Lessons

- **Measure before changing anything.** The limit kept moving: textures, GPU, game thread, drawing thread, GPU.
- **Two threads only help if neither waits for the other.** In 0.12 each took 20 ms, but one after the other they added up
  to 40.
- **Generated code matters.** The runtime header alone (`platform/rt/rt.h`) removed 31 MB of instructions.

## How to measure

1. Play the scene and close the game from the HOME menu.
2. `python tools/log_draws.py log.txt` shows the GPU time of each draw.
3. Create the symbols in the same folder as `prof.bin`, with `aarch64-none-elf-nm uncharted-nx.elf > sym.txt`, and run
   `python tools/prof_where.py <folder> <start> <end> <thread>`. The `.elf` must be from the same version.

## What can still improve

- The dip when the first NPCs load, limited by the drawing thread.
- Measuring at stock clocks.
