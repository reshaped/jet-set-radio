# Engine

## Follow a frame

[`main.c`](src/main.c) sets up the display, memory pools, file system and controllers, then creates the main and scene tasks. Each trip through the main loop reads input, updates the task tree, submits graphics and polls the GD-ROM drive.

| Area | Read first | What to follow |
|---|---|---|
| Input | [`input.c`](src/input/input.c) | Maple ports, buttons, triggers and stick angles |
| Task lifetime | [`task.h`](src/task/task.h), [`list.c`](src/task/list.c) | Parent links, stable IDs and reuse after unlinking |
| Simulation | [`tick.c`](src/task/tick.c), [`update.c`](src/task/update.c) | Queue transitions, callback order, collision and deletion |
| Drawing | [`frame.c`](src/task/frame.c), [`draw.c`](src/task/draw.c) | Camera selection, matrices and draw passes |
| Paused frames | [`queue.c`](src/task/queue.c) | Camera and scene command histories |
| Skaters | [`player.h`](src/player/player.h), [`player_motion_update.c`](src/player/player_motion_update.c) | Player state, poses, movement and animation |
| Enemies | [`enemy_cache.c`](src/enemy/enemy_cache.c), [`enemy_placement.c`](src/enemy/enemy_placement.c) | Asset banks, setup callbacks and spawn positions |
| Camera | [`player_view_setup.c`](src/camera/player_view_setup.c) | Active view in slot 1, replay keys and inactive views |
| Stages | [`group.h`](src/stages/group.h), [`stage_dispatch.c`](src/stages/stage_dispatch.c) | District callbacks, cell changes and object lifetimes |
| Assets | [`relocate.h`](src/archives/relocate.h) | Packed addresses, embedded offsets and pointer fixups |
| Audio | [`stream_driver.c`](src/sound/music/stream_driver.c) | Music, voice, effects and ADX streaming |
| Save data | [`src/save/`](src/save), [`src/vmu/`](src/vmu) | Save screens, device state and LCD feedback |

## Follow a spawn

Each district has a directory under [`src/stages/`](src/stages). In [Shibuya](src/stages/shibuya/spawn.c), a placement's model ID selects its factory and sound. [Cell changes](src/stages/shibuya/tasks.c) create tasks for newly visible objects and retire them as they leave the visible set.

Enemy waves use a separate [setup table](src/enemy/enemy_cache.c). For a tank column, [`setup.c`](src/enemy/tank/setup.c) creates the group and its members. [`route.c`](src/enemy/tank/route.c) sets the pace for the column. Each tank [brakes, turns and tracks the skater](src/enemy/tank/actions.c) independently.

## Game data

[`tools/content.py`](tools/content.py) reads level data, animation and text from the game executable. The [shared manifest](config/content.txt) defines each table's format. The [Japanese](config/jp/content.txt) and [European](config/eu/content.txt) manifests specify where the tables move or change size.

The matching build generates C initializers under `gen/content/` in each program's build directory. The port uses `include/content/` for original data and `include-stub/content/` for disc-free builds. For example, [Kogane's model tables](src/stages/kogane/models.c) pair each model with a texture list. The model addresses come from the selected release and point into `stage_buffer`.

Run `make setup-gdi GDI=/path/to/game.gdi` to index the AFS archives. The US index is `build/dc/assets/index.json`. Japan and Europe keep theirs under `build/dc/jp/assets/` and `build/dc/eu/assets/`. Use the member's ordinal to find an entry without a name.

`make dc-disc` packs the member sizes into the executable. At startup [ADXF](sdk/sofdec/adx_fs.c) looks up each archive's starting sector in the disc directory. Standalone builds without a GDI read the archive headers at startup.

To follow a load, start with the archive names in [`names.h`](src/archives/names.h). [`relocate.h`](src/archives/relocate.h) shows how the game turns packed offsets into pointers.

## Dreamcast integration

The [GCC port](PORTS.md) runs the simulation at 30 Hz (25 Hz in PAL50). With adaptive rendering enabled and enough time to finish, [`pace.c`](engine/dc/pace.c) draws two frames per tick. The first shows the scene halfway through the update. The second shows the current state.

Shine alternates between two framebuffers and two Tile Accelerator banks. After a cut or hold, the port draws one warm-up tick before it resumes midpoint draws. An update that takes at least 1.5 vertical blanks skips that tick’s midpoint without restarting the warm-up.

[`meter.c`](engine/dc/meter.c) measures completed pictures and collects the [timing and profiling pages](PORTS.md#frame-meter).

[`motion.c`](engine/dc/motion.c) saves task transforms and skater poses while Shine waits for the final flip, or before the next update if the flip returned immediately. It interpolates between the two poses unless the slot now holds a different task or the object has moved a long distance. After the extra draw, the engine restores the camera, matrices and pose pointers. Keep timers and sound cues in update callbacks so a second draw can't advance them twice.

[SH4ZAM](https://github.com/gyrovorbis/sh4zam) powers the port's [vector math and trigonometry](engine/dc/math.c). The [game](engine/dc/xmtrx.c) and [Ninja](sdk/include/ninja_zam.h) share the current matrix in the SH-4's XMTRX registers. When transforming a batch, points include the translation and directions ignore it.

The [world compiler](tools/shine_world.py) emits an ordered bank for each populated cell and mission variant. Meshes retain authored strip order. The game uses both windings, matching Ninja's small-polygon culling. UV16 must stay within a quarter texel at 1024 pixels. Compact colors must round-trip exactly, with a block-local ARGB palette available for repeated colors including alpha. Both detail levels and sector padding count toward the 960 KiB limit for each ordinary view and every combination of visible overrides.

The [model compiler](tools/shine_models.py) checks each source archive against the release manifest. It converts supported Ninja Chunk polygon lists into shared draw programs and compiles strip adjacency or bounds for shadow volumes. A program index fits in the unused high half of the vertex terminator. Its low half remains the Ninja end marker. The disc builder checks the linked catalog again before tagging copies of the archive members. The original extracted files stay intact.

A draw checks the tag and the relative addresses of the vertex list, mesh and polygon list. The program records the strip format, packet count and offsets of live parameters. Scripts may change UVs, texture selections and colors in place. Changes to strip lengths, indices or chunk layout invalidate the program. Generated models, list-cache operations and unfamiliar layouts use the Ninja decoder. Compatible surfaces share a stream until the list changes or another API needs its cursor.

The [crowd compiler](tools/shine_crowd.py) builds both views of each supported pedestrian. The joint walk resolves references to earlier joints before a different joint can overwrite the same vertex slot. The [bounds compiler](tools/shine_bounds.py) covers the motion clips used for culling. The distant path projects each joint once, then emits a translucent stream with precomputed strip endings. A near-plane crossing can return to Ninja before any part of that pedestrian reaches the list.

The [skater compiler](tools/shine_skaters.py) pairs body and outline geometry. Cel strips read their projected vertices by index. If a conservative packet bound exceeds the space left on a deferred list, the bridge draws into temporary aligned storage and commits only the packets that fit as a complete run. An allocation failure or an actual overflow rejects the picture.

The [Dreamcast cache](engine/dc/shine_cache.c) preloads the active district synchronously during stage load and lets the heap-backed area loader reserve its 256 KiB buffer before allocating geometry. Fixed-buffer modes need no such allocation. Every cache allocation leaves a contiguous 128 KiB free for new tasks, even if the first view would otherwise fit. The [replay queue](src/task/pool.c) starts with 3,584 blocks and grows by 256 at a time up to 10,240. A failed [task allocation](src/task/create.c) asks the cache to release the arena and retries once. The cache reuses free sector spans, splits long reads at bank boundaries and packs live data only if an individual bank needs contiguous room. It verifies the byte count and CRC across bursts of at most 128 sectors (256 KiB). A failed cancellation retains the DMA destination until GDFS confirms retirement.

For one tick when leaving scale view, Shibuya adds roots 1, 2 and 23 to the camera cell. With all areas ready the three extra roots alone exceed the ordinary view budget on the US disc. Shine draws the combined view when its banks are resident. Otherwise the original district path draws the whole transition and the [meter](PORTS.md#compare-scenery-rendering) shows `EXIT`. This avoids issuing reads for temporary roots or evicting the ordinary view.

After `make setup-gdi`, run `python3 tests/test_shine_world.py` to replay all five districts with simulated heap and drive limits. Set `SHINE_CAMERAS` to the path of a JSON array of Shibuya views with `time` (positive frame number), `cell`, `sx`, `sy`, `V` (16 column-major view matrix elements) and `eye` (three coordinates) to print per-frame opaque, punch-through, translucent and total packet counts. The host uses material templates without live VRAM. It excludes the separate modifier passes.

The port implements Ninja and Kamui over Shine's PowerVR2 driver in [ninja_pvr.c](engine/dc/ninja_pvr.c), [ninja_cnk.c](engine/dc/ninja_cnk.c), [ninja_mod2d.c](engine/dc/ninja_mod2d.c), [ninja_tex.c](engine/dc/ninja_tex.c) and [ninja_xform.c](engine/dc/ninja_xform.c). If a district bank is absent or streaming, [shine_stage.c](engine/dc/shine_stage.c) uses the original district draw.

Shine streams opaque geometry to the Tile Accelerator through the SH-4 store queues. The driver stages the other lists in uncached main RAM and submits them by channel 2 DMA. When an opaque shadow also applies to translucent geometry, the driver can send the same span of modifier packets to both lists. The [route meter](PORTS.md#measure-a-route) reports transfer time and bytes per picture.

[`wide.c`](engine/dc/wide.c) widens the camera view and anchors HUD elements to the left, center or right of the screen. Trails already use projected coordinates. To see which draw calls go through the widescreen adjustment, follow `CALLS` and `SCREEN` in [`tools/gcc.py`](tools/gcc.py).
