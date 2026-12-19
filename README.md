<div align="center">
  <img src=".github/logo.svg" alt="Jet Set Radio" width="180">
  <h1>jet set radio</h1>
  <p align="center">
    Complete matching decompilation of <em>Jet Set Radio</em> with an enhanced Dreamcast port
    <br />
    <a href="#contributing-and-guides"><strong>Explore the docs »</strong></a>
    <br />
    <br />
    100% Matching
    ·
    16:9
    ·
    <a href="https://github.com/gyrovorbis/sh4zam">SH4ZAM</a>
    ·
    <a href="https://github.com/reshaped/shine">Shine</a>
  </p>
  <p align="center">
    <a href="TOOLCHAIN.md#accounting"><img src="https://img.shields.io/badge/matching-100%25-brightgreen" alt="100% Matching"></a>
    <a href="https://github.com/reshaped/jet-set-radio/actions/workflows/check.yml"><img src="https://img.shields.io/github/actions/workflow/status/reshaped/jet-set-radio/check.yml?label=CI" alt="CI"></a>
    <a href="#license"><img src="https://img.shields.io/badge/tools%20%26%20engine-MIT-blue" alt="Tools &amp; engine: MIT"></a>
    <a href="https://github.com/reshaped/jet-set-radio/stargazers"><img src="https://img.shields.io/github/stars/reshaped/jet-set-radio?style=flat" alt="Stars"></a>
    <br />
    <img src="https://img.shields.io/badge/C-89%20%7C%2017-informational" alt="C89 | C17">
    <img src="https://img.shields.io/badge/ISA-SH--4-informational" alt="ISA: SH-4">
    <img src="https://img.shields.io/badge/platform-Dreamcast-orange" alt="Platform: Dreamcast">
  </p>
</div>

A complete matching decompilation of the US, Japanese and European releases of *Jet Set Radio* for the Dreamcast. The [GCC port](#gcc-port) builds from the same sources with GCC 16.2 and [SH4ZAM](https://github.com/gyrovorbis/sh4zam), and draws with [Shine](https://github.com/reshaped/shine).

<!-- progress -->
**100% of the game's code builds from source, byte for byte.**

| Jet Grind Radio (US v1.005) | Code bytes | C | Assembly |
|---|---:|---:|---:|
| Application | 943,590 | 99.5% | 0.5% |
| System | 31,916 | 99.5% | 0.5% |
| SDK and runtime | 572,627 | 98.6% | 1.4% |
| **All (`1ST_READ.BIN`)** | **1,548,133** | **99.2%** | **0.8%** |

*[Accounting](TOOLCHAIN.md#accounting) explains the percentages.*

The matching build [swaps R1 and R2](tools/rswap.py) in seven CodeWarrior functions and uses [shckit](https://github.com/reshaped/shckit) to align one constant pool in Ninja.
<!-- /progress -->

## Build

Set up the [matching toolchain](TOOLCHAIN.md#matching-build) on x86-64 Linux. Pass the same `REGION` to each command. You can switch releases without cleaning.

| Release | Disc | Build option |
|---|---|---|
| [Jet Grind Radio](SHA256SUMS) · USA | MK-51058 v1.005 | `REGION=us` (default) |
| [De La Jet Set Radio](config/jp/SHA256SUMS) · Japan | HDR-0128 v1.001 | `REGION=jp` |
| [Jet Set Radio](config/eu/SHA256SUMS) · Europe | MK-5105850 v1.002 | `REGION=eu` |

Keep the GDI file and its tracks together. This example builds the Japanese release.

```sh
make setup-gdi REGION=jp GDI=/path/to/game.gdi
make REGION=jp
```

For a ZIP containing `track03.bin` at its root, use `make setup REGION=jp DISC=/path/to/disc.zip` instead of `make setup-gdi`. The build [checks every byte](TOOLCHAIN.md#verification) against your disc.

## GCC port

The port starts in 4:3 at the original frame rate. Widescreen and experimental adaptive rendering are optional. The [GCC toolchain](TOOLCHAIN.md#dreamcast-gcc) builds automatically on first use.

[Shine](https://github.com/reshaped/shine) draws every picture. The build compiles scenery, animated models and shadow contours from the game archives. The SH-4 evaluates poses and lights, selects visible geometry and streams opaque polygons through its store queues to the Tile Accelerator. Shine's PowerVR2 driver replaces Kamui. The game's Ninja calls run on top of it. See [Dreamcast integration](ENGINE.md#dreamcast-integration) for details.

```sh
git submodule update --init external/sh4zam
make dc-disc GDI=/path/to/game.gdi
```

Copy `build/dc/disc/` to your optical drive emulator for the US release. [Build a disc](PORTS.md#build-a-disc) lists the other output folders and the European `PAL=50` and `PAL=60` options.

On controller 1, hold **L + R** and tap the D-pad.

| D-pad | Action |
|---|---|
| Right | Switch between 4:3 and 16:9 |
| Down | Toggle the [experimental adaptive frame rate](PORTS.md#controls) |
| Up | Cycle the [frame meter](PORTS.md#frame-meter) through FPS, timings, cache, tasks, phases and off |

The game saves the aspect ratio and frame rate with your VMU settings. The meter starts hidden on every boot.

## Layout

```text
src/       game code by subsystem and the European video selector
sdk/       Katana SDK libraries, C runtime and GCC support headers
engine/    C and assembly added by the GCC Dreamcast port
config/    unit manifests, symbol tables, content manifest, linker script and disc hashes
external/  SH4ZAM submodule and vendored Shine runtime
tools/     build, extraction, linking, toolchain and vendored tools
tests/     host and SH-4 tests for game code, SDK routines, tools and the port
```

## Contributing and guides

With SH4ZAM initialized, run `make check` for the host tests or `make dc-check` to build the port with placeholder assets. Both work without a disc.

- [CONTRIBUTING.md](CONTRIBUTING.md) — workflow, checks, and source style.
- [TOOLCHAIN.md](TOOLCHAIN.md) — compiler paths, build commands and verification.
- [PORTS.md](PORTS.md) — GCC Dreamcast port targets, controls, frame meter, and interpolation limits.
- [ENGINE.md](ENGINE.md) — game loop, subsystem map, disc assets, and Dreamcast port integration.
- [TESTING.md](TESTING.md) — host and disc-free port test suites.

The build uses [gdi](https://github.com/reshaped/gdi) for disc extraction and [shckit](https://github.com/reshaped/shckit) for SHC assembly.

## Acknowledgements

- [Falco Girgis](https://github.com/gyrovorbis/sh4zam), creator of SH4ZAM, for the hand-tuned SH-4 math and memory routines.
- [Luke Street (encounter)](https://github.com/encounter/mwccwrap) for `mwccwrap`, which runs CodeWarrior compiler plugins from the command line.
- [wibo](https://github.com/decompals/wibo), by decompals, for running the Windows compilers on Linux.

## License

The [MIT license](tools/LICENSE) covers the following files unless they carry their own notice.

- `Makefile`, `dc.mk` and `config/dreamcast.ld`
- `sdk/include/zam.h`, `sdk/include/ninja_zam.h` and `sdk/include/dc/render.h`
- Files committed to `.github/`, `engine/`, `sdk/gcc/`, `tools/` and `tests/`

The vendored Shine runtime carries its own [MIT license](external/shine/LICENSE) and [third-party notices](external/shine/THIRD_PARTY_NOTICES).

This project grants no license for the rest of the repository.

This project isn't affiliated with or endorsed by SEGA.
