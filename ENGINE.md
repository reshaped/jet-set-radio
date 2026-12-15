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

To follow a load, start with the archive names in [`names.h`](src/archives/names.h). [`relocate.h`](src/archives/relocate.h) shows how the game turns packed offsets into pointers.

## Dreamcast integration

The [GCC port](PORTS.md) runs the simulation at 30 Hz (25 Hz in PAL50). With adaptive rendering enabled and enough time to finish, [`pace.c`](engine/dc/pace.c) draws two frames per tick. The first shows the scene halfway through the update. The second shows the current state.

After three eligible ticks with enough time for the CPU, tile transfer and renderer, the port switches to one vertical blank per picture. Three late splits in one second of attempts trigger a retry delay. [`meter.c`](engine/dc/meter.c) measures completed pictures and collects the [timing and profiling pages](PORTS.md#frame-meter).

[`motion.c`](engine/dc/motion.c) saves task transforms and skater poses while Kamui waits for the final flip, or before the next update if the flip returned immediately. It interpolates between the two poses unless the slot now holds a different task or the object has moved a long distance. After the extra draw, the engine restores the camera, matrices and pose pointers. Keep timers and sound cues in update callbacks so a second draw can't advance them twice.

[SH4ZAM](https://github.com/gyrovorbis/sh4zam) powers the port's [vector math and trigonometry](engine/dc/math.c). The [game](engine/dc/xmtrx.c) and [Ninja](sdk/include/ninja_zam.h) share the current matrix in the SH-4's XMTRX registers. When transforming a batch, points include the translation and directions ignore it.

[`wide.c`](engine/dc/wide.c) widens the camera view and anchors HUD elements to the left, center or right of the screen. Trails already use projected coordinates. To see which draw calls go through the widescreen adjustment, follow `CALLS` and `SCREEN` in [`tools/gcc.py`](tools/gcc.py).
