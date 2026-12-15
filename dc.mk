# The port uses one freestanding toolchain for the game, SDK and engine.
SH_ELF ?= tools/sh-elf
TOOLCHAIN_MAKE := $(MAKE)
export SH_PREFIX := $(SH_ELF)/bin/sh-elf-
export GDI
SH4ZAM := external/sh4zam/include/sh4zam/shz_vector.h

.PHONY: toolchain dc dc-files dc-images dc-disc dc-check setup-gdi test-port
toolchain:
ifeq ($(SH_ELF),tools/sh-elf)
	$(PYTHON) tools/toolchain.py --make "$(TOOLCHAIN_MAKE)"
else
	@"$(SH_PREFIX)gcc" -dumpfullversion
endif

$(SH4ZAM):
	@echo 'Run git submodule update --init external/sh4zam' >&2
	@exit 1

build/gdi: tools/gdi/main.c tools/gdi/gdi.c tools/gdi/gdi.h dc.mk build/host.config
	@mkdir -p $(@D)
	$(CC) -O2 -std=c99 $(filter %.c,$^) -o $@

ORIG := orig/$(if $(filter-out us,$(REGION)),$(REGION)/)
GAME := $(ORIG)$(if $(filter eu,$(REGION)),$(if $(filter 50,$(PAL)),JET_PAL.BIN,JET.BIN),1ST_READ.BIN)

setup-gdi $(GAME): | build/gdi
	@test -n "$$GDI" || { echo 'run make setup DISC=... or supply GDI=...'; exit 1; }
	$(PYTHON) tools/dc.py --extract "$$GDI"

dc-files dc-images: dc
dc: $(GAME) build/shckit $(SH4ZAM) toolchain
	$(PYTHON) tools/gcc.py -j $(JOBS)

ifeq ($(strip $(GDI)),)
dc-disc:
	@echo 'set GDI to the original .gdi file' >&2
	@exit 1
else
dc-disc: dc build/gdi
	$(PYTHON) tools/dc.py --disc "$$GDI"
endif

dc-check: test-port build/shckit $(SH4ZAM) toolchain
	$(PYTHON) tools/gcc.py --check -j $(JOBS)
	$(PYTHON) tests/test_zam.py

PORT_SRC := $(sort $(wildcard engine/dc/*.c)) external/sh4zam/source/sw/shz_xmtrx_sw.c
PORT_FLAGS := -O3 -ffast-math -ffp-contract=fast -fno-strict-aliasing -Wall -Wextra -Werror \
              -DSHZ_ATAN2F_TERMS=7 -Isrc -Iengine/dc -isystem external/sh4zam/include -Wno-unknown-pragmas
PORT_HEADERS = $(sort $(shell find src engine/dc sdk/gcc sdk/include external/sh4zam/include -name '*.h' 2>/dev/null))

test-port: build/host/port build/host/port-pal50
	build/host/port
	build/host/port-pal50
	$(PYTHON) tests/test_sh4zam_splash.py
build/host/port-pal50: PORT_REGION = -DJGR_EU -DJGR_PAL50
build/host/port build/host/port-pal50: tests/port.c $(PORT_SRC) $(PORT_HEADERS) dc.mk $(SH4ZAM) build/dc.config
	@mkdir -p $(@D)
	$(CC) -std=gnu17 -DNONMATCHING $(PORT_REGION) $(PORT_FLAGS) -idirafter sdk/include $(filter %.c,$^) -lm -o $@

export PORT_FLAGS PORT_SRC
# Record the names too, so removing a header invalidates the host binary.
build/dc.config: FORCE
	$(call write_config,"$$SH_PREFIX" "$$PORT_FLAGS" "$$PORT_SRC" "$$CC" $(PORT_HEADERS))
