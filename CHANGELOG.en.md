# Version history

[Português](CHANGELOG.md) · **English**

Each version was tested on the console before the next one. All of them are from 28 December 2026. The repository starts at
0.13.0; the earlier ones are listed here as a record.

## 0.13.0

**A locked 30 fps in the prologue, shootout included, at high resolution.**

- The game no longer waits for its own frame to be drawn: the display thread does the waiting, as on the Vita.
- Settings are now saved. On the Switch, renaming a file does not replace an existing one, so they were being lost.
- High resolution (1440x408) on by default.
- The search for menus on screen runs every four frames during play.

## 0.12.0
- FXAA, soft shadows with 4 samples, and high resolution with L3 + R3.
- In the test: a minimum of 25 fps in the shootout at high resolution.

## 0.11.0
- Lighter pixel shaders: half-precision values are no longer converted at every step. GPU time per frame fell to about
  half.
- Softer textures (`tex_soft`).

## 0.10.0
- Vertices that do not change stay on the GPU.
- The screen is only presented when there is a new frame.
- GPU time per shader program in the log.

## 0.9.0
- Drawing on a thread of its own.
- The game's code recompiled with a leaner runtime header: from 86 to 55 MB. The old and the new code were compared on
  random data in an emulator.
- Open scene from 15 to 23 fps.

## 0.8.0
- **+** button fixed (every button after it was shifted).
- The controller is read without waiting for the screen, with less delay.
- The most used functions placed together in the executable.

## 0.7.0
- Image conversion passes with their numbers fixed in the shader: menu from 20 to 41 fps.

## 0.6.0
- Memory protection fixed: textures are no longer checked in full every frame.
- On-screen fps counter, and GPU time per target in the log.

## 0.5.0
- First tracking of writes to textures, and a profiler.

## 0.4.0
- **First playable version**, at 4 to 6 fps. SDL had been refusing the driver because it is not certified.

## 0.3.0
- Fixed the crash at startup: the driver needs the TPIDR_EL0 register, which libnx leaves at zero.

## 0.2.0
- Video on the GPU, sound, controller and touch.

## 0.1.0
- The game starts on the console, still with a black screen.
