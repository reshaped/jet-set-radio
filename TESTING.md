# Testing

## Host tests

Use Python 3.10 or newer and a C compiler with GNU C17 support. Both suites run without a disc.

```sh
git submodule update --init external/sh4zam
make check
```

| Target | Coverage |
|---|---|
| `make test` | Game logic, SDK routines and build tools |
| `make test-port` | Projection, SH4ZAM math, splash decoding, animation, 50/60 Hz frame pacing and controller shortcuts |

The [Python tests](tests) compile small C programs against the game sources. For example, this runs just the model blending test.

```sh
python3 -m unittest discover -s tests -p test_motion.py -k blend_model_tree -v
```

The host suite covers regional input, animation, timing and save data. With `orig/1ST_READ.BIN` available, the suite also compares compiled data against the disc and tests Kogane's lighting tables. Checks for specific [build tools](TOOLCHAIN.md) skip automatically when those tools are missing.

The [port tests](tests/port.c) simulate CPU and graphics timings to check when the engine draws an extra frame and how it restores the scene afterward.

## Disc-free Dreamcast build

`make dc-check` runs the port tests and links the game, SDK and engine with [SuperH GCC](TOOLCHAIN.md#dreamcast-gcc). It uses placeholder assets.

The [SH-4 tests](tests/test_zam.py) run compiled Ninja, Shine, SH4ZAM and runtime routines on an [instruction model](tests/sh4.py). They check the results, saved registers and memory writes, including in-place transforms and matrices aligned to four bytes. The stage tests check each packet when the SH-4 flushes the store queue. They cover both palette colors and full-precision texture coordinates.

To play the port, [build a disc](PORTS.md#build-a-disc) from your own GDI.
