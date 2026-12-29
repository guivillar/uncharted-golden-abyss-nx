# How it works

[Português](ARCHITECTURE.md) · **English**

```
the game's code in C (generated on your PC)
        │  platform/rt/rt.h
abyssport's runtime: the Vita's kernel, files, sound and GXM   patches/0001
        │
SDL3: window, GPU, sound, controller, touch                    patches/0002 + platform/nx/sdlsrc
        │
NVK (Vulkan) and libnx                                         platform/nx
```

## Folders

| Folder | What it has |
|---|---|
| `patches/` | the changes to abyssport and SDL |
| `platform/nx/` | the Switch part |
| `platform/rt/` | the header the game's code uses |
| `scripts/` | the build |
| `tools/` | generators and log readers |

## Memory

The game sees 4 GiB of addresses. Only what is used gets real memory, in 2 MiB blocks, as *process code memory*: the kind
whose page protection the system lets a program change. That is how the port knows which textures the game has changed, and
rereads only those (`platform_switch.c`).

## Memory faults

Writing to a protected page raises an exception. `exc_switch.c` saves the thread's state, unlocks the page and returns to
the point where it stopped.

## Threads

- The **game** thread puts each draw in a queue and moves on.
- The **drawing** thread translates the queue for the GPU.
- The **display** thread waits for the frame to be ready and shows it.

The driver is partly written in Rust and uses the `TPIDR_EL0` register, which libnx leaves at zero: each thread sets it when
it starts.

## Video

abyssport translates the Vita's shaders to SPIR-V, and the driver compiles them on the console, with a cache on the card.
Passes that reread an image in another format use a version of their own (`view_baked.frag`), with each pass's numbers
stored as constants.

## Input

The controller appears to SDL as a virtual gamepad, and the screen as fingers. Sound goes out through `audout`.
