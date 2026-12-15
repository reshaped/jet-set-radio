# Toolchain

Use `make game` for the original Dreamcast programs and `make dc` for the [widescreen port](PORTS.md).

## Matching build

[wibo](https://github.com/decompals/wibo) runs the Windows build tools on x86-64 Linux. **Metrowerks CodeWarrior** compiles most of `src/`. The build runs the Katana R9 plugin through `mwccwrap` and uses the R11b command-line tools for the other CodeWarrior units. **Hitachi SHC** builds `sdk/` and a few game files.

Install GNU Make, Python 3.10 or newer, a C compiler and wibo. On Debian or Ubuntu, install the Windows cross-compiler and SuperH linker with

```sh
sudo apt install gcc-mingw-w64-i686 binutils-sh4-linux-gnu
```

Paths are relative to the repository root. Set the environment variables below to use other locations.

| Variable | Default | Required files |
|---|---|---|
| `WIBO` | `../wibo/build/installed/wibo` | wibo executable |
| `SHC_ROOT` | `../toolchains/shc-releases` | Hitachi SHC compilers in `R11` and `R13`, assembler and linker in `R32` |
| `KATANA_ROOT` | `../sdks/katana-sdks` | Metrowerks CodeWarrior: `MW_C-C++_SH.dll` from `Katana-R9`, `mwshc.exe` and `mwasmshx.exe` from `Katana-R11b` |
| `SH_LD` | `sh4-linux-gnu-ld` | SuperH linker in `local/cross/usr/bin/` or on `PATH` |

Use `REGION=us` (default), `REGION=jp` or `REGION=eu` for [your disc](README.md).

```sh
make setup-gdi GDI=/path/to/game.gdi
make game
```

For a ZIP with `track03.bin` at its root, use `make setup DISC=/path/to/disc.zip` for the first step.

## Verification

The build compares each linked section with the original and checks the final SHA-256 digest. Embedded assets come from your disc. Run `make complete REGION=eu JOBS=8` for a fresh European build with eight workers.

| Release | Original files | Executables, maps and `progress.json` |
|---|---|---|
| [USA](SHA256SUMS) | `orig/` | `build/1ST_READ/images/` |
| [Japan](config/jp/SHA256SUMS) | `orig/jp/` | `build/jp/images/` |
| [Europe](config/eu/SHA256SUMS) | `orig/eu/` | `build/eu/images/` |

The European matching build always rebuilds the selector (`1ST_READ.BIN`) and both games (`JET.BIN` and `JET_PAL.BIN`). Only the [GCC port](PORTS.md#build-a-disc) uses `PAL=60` or `PAL=50` to choose one.

## Accounting

The [README table](README.md) counts linked code bytes in the US `1ST_READ.BIN`, excluding data and padding. Each row shows the share of its code from C files (`.c`) and assembly files (`.s` and `.src`).

The C total combines four entries under `by_language` in the [build report](#verification). Alongside `C`, it includes files with inline assembly (`mixed`), register swaps (`rswap`) and the constant pool alignment in [`njControl.c`](sdk/ninja/njControl.c) (`layout`).

## Dreamcast GCC

Install GNU Make, Python 3.10 or newer, C and C++ compilers, `curl` and `tar` with gzip and xz support.

```sh
git submodule update --init external/sh4zam
make dc-check
```

The first run builds GCC 16.2.0 and binutils 2.47 in `tools/sh-elf/`. To reuse an existing toolchain, set `SH_ELF` to the directory containing `bin/sh-elf-gcc`.

`make dc-check` links the port with placeholder assets and runs the [host and SH-4 tests](TESTING.md#disc-free-dreamcast-build). After disc setup, `make dc` writes `1ST_READ.BIN` to the selected [port output folder](PORTS.md#build-a-disc).
