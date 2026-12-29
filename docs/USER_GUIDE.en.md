# User guide

[Português](USER_GUIDE.md) · **English**

## Starting

Always from the HOME menu shortcut. From the Album the console gives it too little memory, and `log.txt` says so:
`opened as an applet`. To quit, close it from the HOME menu.

## Touch

The Vita game uses the screen for menus, drawings and moves. Use the Switch's screen the same way. The first start shows a
card explaining the ways to touch; it is only a notice, and all of them always work.

The Switch does not have the Vita's rear touch pad. The port has no button of its own for it yet, and the parts of the
campaign that may need it have not been tested.

## Picture

**L3 + R3** switches between 720x408 and 1440x408 during play. The choice is saved.

The settings are in `settings.ini`. Edit it with the game closed:

| Setting | Values |
|---|---|
| `full_res_world` | 0 or 1 |
| `post_aa` | 0 off, 1 FXAA |
| `shadow_filter` | 0 off, 1 soft |
| `tex_soft` | 0 (original) to 3; default 0.6 |
| `osd` | 0 or 1: fps on screen |

If you want more headroom, turn off `full_res_world` first.

## Logs

| File | What it has |
|---|---|
| `log.txt` | the last session: fps, memory and GPU times |
| `log-anterior.txt` | the session before it |
| `prof.bin` | where each thread spent its time |

## Test switches

An `env.txt` file in the port's folder takes one `NAME=value` line per switch:

| Name | Effect |
|---|---|
| `RECOMP_GFX_THREAD=0` | draws on the game's thread, as before 0.9 |
| `NX_FLIP_ASYNC=0` | the game waits for its own frame again, as before 0.13 |
| `RECOMP_GPU_HALF_FWD=0` | shaders as before 0.11 |
| `RECOMP_GPU_NO_VSTAT=1` | vertices as before 0.10 |
| `NX_PROF=0` | turns the profiler off |
| `NX_LANGUAGE=pt` | the port's notices in Portuguese |

If something fails, trying them one at a time helps find the cause.
