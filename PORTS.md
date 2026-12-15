# Dreamcast port

The Dreamcast port builds all three [releases](README.md) with [SuperH GCC](TOOLCHAIN.md#dreamcast-gcc) and [SH4ZAM](https://github.com/gyrovorbis/sh4zam).

## Requirements

Install GNU Make, Python 3.10 or newer, C and C++ compilers, `curl` and `tar` with gzip and xz support. The [cross-compiler](TOOLCHAIN.md#dreamcast-gcc) builds automatically on first use. To try the build without a disc, use [`make dc-check`](TESTING.md#disc-free-dreamcast-build).

## Build a disc

Keep the `.gdi` file and its tracks together outside `build/`. If you have a CHD, extract the tracks first.

```sh
mkdir -p local/disc
chdman extractcd -i "/path/to/Jet Grind Radio (USA).chd" -o local/disc/game.gdi
```

Run `git submodule update --init external/sh4zam` once. Choose the command for your disc.

| Release | Command | Copy to your optical drive emulator |
|---|---|---|
| USA | `make dc-disc GDI=local/disc/game.gdi` | `build/dc/disc/` |
| Japan (De La) | `make dc-disc REGION=jp GDI=local/disc/game.gdi` | `build/dc/jp/disc/` |
| Europe, 60 Hz | `make dc-disc REGION=eu PAL=60 GDI=local/disc/game.gdi` | `build/dc/eu/60/disc/` |
| Europe, 50 Hz | `make dc-disc REGION=eu PAL=50 GDI=local/disc/game.gdi` | `build/dc/eu/50/disc/` |

The European port boots directly at the selected rate. Use 60 Hz for VGA. Each build replaces only its own `disc/` folder.

## Build targets

These paths show the default US build. The table above lists the output folder for each release.

| Target | Result |
|---|---|
| `make setup-gdi GDI=local/disc/game.gdi` | `orig/1ST_READ.BIN` and indexed assets in `build/dc/assets/` |
| `make dc` | Executable, ELF, map, symbol list and manifest in `build/dc/` after `make setup-gdi` or `make setup` |
| `make dc-disc GDI=local/disc/game.gdi` | Playable GDI and tracks in `build/dc/disc/` (runs disc setup automatically) |
| `make dc-check` | Disc-free link with placeholder assets, host engine tests and SH-4 tests |

If you only have a disc ZIP, run `make setup DISC=/path/to/disc.zip` and `make dc` to build the executable alone. A playable disc requires the `.gdi` and its tracks. Pass `JOBS=N` to cap parallel compiles and LTO workers.

## Controls

Hold **L + R** on controller 1 and tap the D-pad. Press A or Start to skip the SH4ZAM logo at startup.

| D-pad | Switch | Default |
|---|---|---|
| Right | 4:3 or 16:9 | 4:3 |
| Down | Original or experimental adaptive frame rate | Original |
| Up | FPS → timings → cache → tasks → off | Hidden |

👷 **60 FPS is experimental.** Most stages can't sustain it yet. We're optimizing the renderer.

Match your display to the selected aspect ratio. The next system save records the aspect ratio and frame rate on the VMU. A shortcut used before loading takes priority over that setting for this session. The frame meter resets on boot.

## Frame meter

Hold L and R and tap Up once for a small FPS counter below the stage clock. It counts new pictures shown on screen over half a second. Tap Up again for timings, again for cache counters and once more for the slowest tasks. The next press hides the meter.

### Timings

The game runs at 30 updates per second, or 25 in PAL50. Adaptive mode can display two pictures per update, one every 16.7 ms at 60 Hz or 20 ms at 50 Hz. `SPLIT 15/15` means every update in the sample drew both pictures. `LATE` counts splits that took more than two vertical blanks.

`HELD` means no updates split. `MIXED` means some did. The next line gives the last reason and, during a retry delay, the number of ticks left. Pauses, cutscenes, the countdown and camera cuts can all hold the game at its original frame rate.

| Milliseconds | Average and peak cost |
|---|---|
| `STEP` | One game update |
| `DRAW` | Drawing one picture on the CPU |
| `TA` | Sending the remaining lists to the tile accelerator |
| `BUSY` | CPU time since the last flip, including any update, plus the TA transfer |
| `RENDER` | PowerVR rendering time for the last completed picture |
| `WAIT` | Time in the flip after the TA transfer |

Compare `BUSY` and `RENDER` separately against the time for one refresh. They overlap. `CPU + GPU` means both paths ran over. `CPU + TA + GPU` means the CPU fit until it submitted the remaining lists, and rendering also ran over. A high `WAIT` can simply mean the game finished early.

### Cache and tasks

The cache page samples instructions, cycles, cache misses and stall times for updates and draws. `IC` is the instruction cache and `OC` is the operand cache. A dash means the hardware counter has no reading.

The tasks page ranks callbacks by milliseconds per update or picture, combining repeated calls. It shows the four most expensive draws and three most expensive updates. Look up callback addresses in the same build's `game.sym`. Per-task timing runs only on this page.

The last two rows show average and peak list sizes per picture in KiB, before the meter draws. `OP` is opaque geometry, `TP` translucent, `PT` punch-through and `SHAD` both shadow lists combined. Translucent geometry goes straight to the tile accelerator during `DRAW`. The other lists transfer at the flip.

## Crash screen

A CPU exception stops the game and displays the fault, registers, possible callers, stage, area and tick. Photograph the screen and keep the matching `game.elf` and `game.sym`. The watchdog also shows a warning after 10 seconds without a vertical blank or 30 seconds without a new picture. A stalled game can resume if it starts drawing again.

## Scope and limits

Widescreen expands the horizontal view at the original 640×480 resolution. The HUD stays near the screen edges and menus stay centered.

Adaptive mode draws a halfway frame when both the CPU and PowerVR have time. Pauses, camera cuts, the opening countdown and offscreen rendering can suspend interpolation. Repeated late frames extend the wait before it tries again.

Camera movement, task transforms and skater poses interpolate. Effects, HUD animations and other characters' joints can still change only once per game update. See [Dreamcast integration](ENGINE.md#dreamcast-integration) for the code.
