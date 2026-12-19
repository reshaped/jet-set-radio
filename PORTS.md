# Dreamcast port

The Dreamcast port builds all three [releases](README.md) with [SuperH GCC](TOOLCHAIN.md#dreamcast-gcc) and [SH4ZAM](https://github.com/gyrovorbis/sh4zam).

## Requirements

The game ships the Shine runtime and SHNW encoder in [external/shine](external/shine). Run `python3 tools/vendor_shine.py --check` to verify the file hashes offline. Add `../shine` to compare the files with the pinned Git commit. Use `SHINE=/path/to/shine` to test a checkout directly. After committing the library changes, run `python3 tools/vendor_shine.py ../shine` to refresh the snapshot.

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

After `make setup-gdi`, `make dc` can regenerate the Shine banks and executable from the extracted archives without opening the disc. The manifest includes the hash of the resulting `STAGECHK.AFS`. Use the generated archive with its matching executable. A program-only setup without those archives uses district scenery and displays `BOUND` in a Shine build.

If you only have a disc ZIP, run `make setup DISC=/path/to/disc.zip` and `make dc` to build the executable alone. A playable disc requires the `.gdi` and its tracks. Pass `JOBS=N` to cap parallel compiles and LTO workers.

### Compare scenery rendering

Shine is on by default. The disc build appends pre-lit scenery banks to `JETRADIO/STAGECHK.AFS` and tags supported models in temporary copies of the original archives. Keep these archives and the boot program from the same build. The game selects mission rows, detail levels and textures at draw time. The default banks include static city shadows. Neon UVs advance once per tick. Moving shadows draw for each picture.

The phases page shows `BANK CACHE` for residency and reads, `MATERIALS` for binding, and `SHNW DRAW` for projection and packet submission. The cache page shows scenery blocks drawn and tested, positions transformed and packets written per picture. The live neon and model draws are counted separately.

Wait for `SHNW` on the timings page before comparing views. The meter and route show a fallback or incomplete list if any sampled draw encountered one.

| Label | Meaning |
|---|---|
| `SHNW` | The world renderer drew the fixed scenery |
| `LOAD` | Geometry is streaming. Ninja's district draw fills the picture |
| `EXIT` | Shibuya used Ninja's district draw for the tick leaving scale view. Some return cells were absent from the cache |
| `HEAP` / `LIMIT` | The visible banks exceed available heap space or the compiled working set limit |
| `DISC` / `DATA` | The archive could not be read or a bank failed validation |
| `TEX` / `BOUND` | A texture is unavailable or the scene has no matching world directory or view |
| `FULL` | A polygon list ran out of space. The renderer stopped at a block boundary |
| `NONE` | No world draw was recorded |

To compare the complete renderers, build two discs.

```sh
make dc-disc GDI=local/disc/game.gdi SHINE_SCENERY=1
make dc-disc GDI=local/disc/game.gdi SHINE_SCENERY=0
```

The second command uses Ninja’s district draw and skips the compiled model paths. Both builds use Shine’s PowerVR2 driver. The US comparison disc goes in `build/dc/baseline/disc/`. For other releases, insert `baseline/` before `disc/` in the table above. The switch also works with `make dc` and `make dc-check`.

Start at the original frame rate with the same stage, camera and aspect ratio. Compare `BUSY` and `RENDER` on the [timings page](#timings). If `DRAW` dominates CPU time, use [phases](#phases) to see where the two builds differ.

### Measure a route

In a Shine build, tap **L + R + X** on a detailed page and keep skating. The panel hides for ten seconds of game time. Repeat the shortcut to cancel or close the results.

`SHOWN 600/601` means one refresh repeated a picture, even if the counter rounds to 60 FPS. The route follows each render through the flip that displays it. A tick normally takes two vertical blanks.

`MID` and `FINAL` cover only ticks that drew both pictures. The midpoint includes the game update. `GAPS` counts how often each picture took more than one blank to reach the screen after the previous picture. Switching back to a single draw can delay the preceding final by one blank.

Tap **L + R + Up** on the results to switch between the summary and details. `P95` gives the 95th percentile for CPU, TA and GPU separately. The first gap and the slowest pair show actual picture times. `2V` means two blanks between pictures. Ties go to the pair with the most CPU and TA time.

`OVER 1V` counts pictures above one refresh separately for PowerVR core rendering (`GPU`) and CPU plus exposed Tile Accelerator wait (`BUSY`). Both counts can include the same picture.

`DMA MS` shows the mean and peak time from the first channel 2 transfer to the last completion interrupt for each picture. `DMA KIB` shows the mean transfer size in KiB, including end markers, empty lists and shadow spans sent twice.

## Controls

Hold **L + R** on controller 1 and tap the D-pad. Press A or Start to skip the SH4ZAM logo at startup.

| D-pad | Switch | Default |
|---|---|---|
| Right | 4:3 or 16:9 | 4:3 |
| Down | Original or adaptive frame rate | Original |
| Up | FPS → timings → cache → tasks → phases → off | Hidden |

Match your display to the selected aspect ratio. The next system save records the aspect ratio and frame rate on the VMU. A shortcut used before loading takes priority over that setting for this session. The frame meter resets on boot.

## Frame meter

Hold L and R and tap Up once for a small FPS counter below the stage clock. It counts new pictures shown on screen over about half a second. Detailed pages show `SHINE`, `NINJA` or the separate `BASELINE` build. Compare like pages across builds. The extra counters and the panel itself take time.

### Timings

The game runs at 30 updates per second, or 25 in PAL50. Adaptive mode can display two pictures per update, one every 16.7 ms at 60 Hz or 20 ms at 50 Hz. `SPLIT 15/15` means every update in the sample drew both pictures. `LATE` counts splits that took more than two vertical blanks.

`HELD` means no updates split. `MIXED` means some did. The next line gives the last hold reason. Pauses, cutscenes, the countdown, camera cuts and single-tick update spikes over 1.5 blanks can all hold a tick at its original frame rate.

| Milliseconds | Average and peak cost |
|---|---|
| `STEP` | One game update |
| `DRAW` | Drawing one picture on the CPU, before the meter |
| `OTHER CPU` | Time outside the update and draw, including vblank callbacks, input, interpolation and the meter |
| `CPU` | From the previous flip's release to the start of this flip |
| `TA` | Time from flip entry until the tile accelerator finishes or the flip releases, whichever comes first. Zero when the lists finished before flip entry |
| `BUSY` | `CPU` plus `TA` |
| `RENDER` | PowerVR rendering time for the last completed picture |
| `WAIT` | Time in the flip after subtracting the TA transfer |

On a split tick, Shine can check collisions during the first picture's transfer. `STEP` includes the full scan, even when it overlaps `TA` or `WAIT`. All other rows are per picture. Peaks can come from different pictures.

If the first submission runs a little late, Shine can display the previous picture on time and start rendering as soon as the TA finishes. Both the render and the second submission still have to fit before the next blank.

Compare `BUSY` and `RENDER` separately against one refresh in adaptive mode or two at the original rate. They overlap. `CPU + GPU` means both ran over. `CPU + TA + GPU` means the CPU fit until it submitted the remaining lists, and rendering also ran over. A high `WAIT` can simply mean the game finished early.

### Cache and tasks

The cache page rotates the SH-4's two counters between instructions and cycles, cache misses, and stall times on successive updates. `IC` is the instruction cache and `OC` is the operand cache. Dashes mean a sample is incomplete.

In Shine builds, `SHNW BLOCKS` shows how many compiled scenery blocks drew out of those tested this picture. `POS` counts vertices projected and `PACKETS` counts 32-byte header and vertex packets written to the Tile Accelerator.

The tasks page ranks callbacks by milliseconds per update or picture, combining repeated calls. It shows the four most expensive draws and three most expensive updates. Look up callback addresses in the same build's `game.sym`. Per-task timing runs only on this page.

The table shows average and peak list sizes per picture in KiB, before the meter draws. `OP` is opaque geometry, `TP` translucent and `PT` punch-through. `OM` and `TM` are the modifier volumes for opaque and translucent surfaces. Shine streams `OP` directly into the Tile Accelerator during `DRAW`. It stages deferred lists in uncached P2 memory for channel 2 DMA.

`SHARED OM+TM` shows duplicate CPU writes saved per picture. `SHADOW SKIP` counts fixed shadow faces removed before screen clipping. `TM SKIP` reports two separate savings. The tile count covers tiles without translucent shadow receivers. The KiB count measures geometry kept out of the second transfer by reading the opaque shadow list where both lists agree.

### Phases

Every fifth picture gets a detailed draw breakdown. This alternates between midpoint and final pictures during continuous splits. `3/15 PICS` means three of fifteen pictures contributed to the rows below. The FPS counter still covers the whole interval.

| Part of `CPU DRAW` | Work |
|---|---|
| `TREE+CULL` | Scenery tree traversal, object transforms and visibility tests |
| `XFORM+LIGHT` | Scenery vertex projection and lighting |
| `MATERIALS` | Polygon commands and material state |
| `STRIPS` | Triangle strip processing and submission |
| `MODIFIERS` | Fixed stage modifier volumes |
| `OTHER DRAW` | All remaining draw time, including characters, effects and the HUD |

These rows divide the draw time of each sampled picture. `CPU ALL` includes that draw and any update. `TA WAIT` and `GPU PREV` show the exposed TA wait and last displayed render. `FLIP WORK` measures preparation during the flip. It can overlap the transfer and rendering. Short spikes can fall between phase samples.

## Crash screen

A CPU exception stops the game and displays the fault, registers, possible callers, stage, area and tick. Photograph the screen and keep the matching `game.elf` and `game.sym`. The watchdog warns after 10 seconds without a vertical blank or a new picture. Before the first game tick it allows 30 seconds for a new picture. A stalled game can resume if it starts drawing again.

`TASK HEAP ERROR` reports the task ID, requested bytes, total free bytes and largest free block in hexadecimal. The game shows this immediately if task allocation still fails after releasing any scenery memory it can safely reclaim. `TA DMA RESET TIMEOUT` reports a graphics transfer that failed to stop during a reset. Both errors stop the game. A+B+X+Y+Start requires the main loop to be running.

## Scope and limits

Widescreen expands the horizontal view at the original 640×480 resolution. The HUD stays near the screen edges and menus stay centered.

Adaptive mode draws a halfway frame whenever the scene is live and the update fits inside 1.5 vertical blanks. Pauses, camera cuts, the opening countdown, offscreen rendering and single-tick update spikes suspend splitting for that tick and resume automatically on the next tick.

The camera, task transforms, skater poses and continuing pedestrian steps interpolate. Pedestrians snap to their new pose on clip changes and teleports. Some effects, HUD animations and other characters' joints still advance once per game update. See [Dreamcast integration](ENGINE.md#dreamcast-integration) for the code.
