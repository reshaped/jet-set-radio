# Contributing

Better names, clearer C, new tests and fixes to the [Dreamcast port](PORTS.md) are welcome. The [build guide](README.md#build) covers the first build. If you're unsure how to approach a change, open an issue or a draft pull request.

## Sending a change

Target `main` and keep each change in its own commit. Describe what changed, how you tested it and any open questions in the pull request.

By sending a pull request, you dedicate whatever rights you hold in your change to the public domain under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Never commit disc images, original binaries, extracted assets, toolchains, save data or generated build files.

## Checks

Run [`make check`](TESTING.md) and `make lint` before submitting. Both work without a disc. Use `make format` to apply formatting. The formatting targets run clang-format 22.1.8 through `uv` or a local copy set with `FORMAT=/path/to/clang-format`.

| Change | Additional checks |
|---|---|
| Shared game code or unit tables | `make game` |
| SDK or linker | `make native` |
| Port code or GCC flags | `make dc-check` and, for gameplay changes, `make dc-disc` with your disc |
| Performance or frame pacing | Compare the same scene and display settings. Include the scene and the [frame meter](PORTS.md#frame-meter) readings for `FPS`, `TICKS` and `LATE`. |

## Changing shared game code

Use the [engine guide](ENGINE.md) to find the subsystem. For a task, start where it's created to see who owns it and what its callbacks receive.

Run a [matching build](TOOLCHAIN.md#matching-build) before and after the change. Check callers for field offsets, array bounds, signedness and callback arguments. Put shared declarations in the subsystem's header and add a focused [test](TESTING.md).

Declare pointer tables and handle relocation in C. For a table of archive addresses, [`tools/content.py`](tools/content.py) checks each address against its load buffer and emits a typed C initializer. Add the table's address, format and count to [`config/content.txt`](config/content.txt) and test with both real and placeholder data.

## Working on the Dreamcast port

Keep port-specific drawing code in [`engine/dc/`](engine/dc) and use SH4ZAM for math on the frame path. Check call redirects in [`tools/gcc.py`](tools/gcc.py) for gameplay, HUD and offscreen rendering. The next tick should start with the same state whether the engine drew one frame or two.

## Writing for this tree

Use `/* */` comments in C. Keep game notes short and lowercase, without a closing period. Explain ownership, units, limits or unexpected behavior. Preserve proper names, licenses, compiler pragmas and assembly annotations.
