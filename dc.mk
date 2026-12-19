# The port uses one freestanding toolchain for the game, SDK and engine.
SH_ELF ?= tools/sh-elf
TOOLCHAIN_MAKE := $(MAKE)
export SH_PREFIX := $(SH_ELF)/bin/sh-elf-
export GDI
SH4ZAM := external/sh4zam/include/sh4zam/shz_vector.h
SHINE ?= external/shine
SHINE_SCENERY ?= 1
ifneq ($(words $(filter 0 1,$(SHINE_SCENERY))) $(words $(SHINE_SCENERY)),1 1)
$(error set SHINE_SCENERY to 0 or 1)
endif
export SHINE SHINE_SCENERY
SHINE_CORE_SRC := $(SHINE)/src/core/world.c $(SHINE)/src/pvr/world.c
SHINE_SRC := $(SHINE_CORE_SRC) $(SHINE)/src/pvr/hw_dc.c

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

$(SHINE_SRC):
	@echo 'Missing $@. Set SHINE to the Shine source directory (default external/shine)' >&2
	@exit 1

build/gdi: tools/gdi/main.c tools/gdi/gdi.c tools/gdi/gdi.h dc.mk build/host.config
	@mkdir -p $(@D)
	$(CC) -O2 -std=c99 $(filter %.c,$^) -o $@

ORIG := orig/$(if $(filter-out us,$(REGION)),$(REGION)/)
GAME := $(ORIG)$(if $(filter eu,$(REGION)),$(if $(filter 50,$(PAL)),JET_PAL.BIN,JET.BIN),1ST_READ.BIN)

setup-gdi $(GAME): | build/gdi
	@test -n "$$GDI" || { echo 'run make setup DISC=... or supply GDI=...'; exit 1; }
	$(PYTHON) tools/dc.py --extract "$$GDI"

# A ZIP setup can provide the program without the stage archives.
dc-files dc-images: dc
dc: $(if $(strip $(GDI)),setup-gdi,$(GAME)) build/shckit $(SH4ZAM) $(SHINE_SRC) toolchain
	$(PYTHON) tools/gcc.py -j $(JOBS)

ifeq ($(strip $(GDI)),)
dc-disc:
	@echo 'set GDI to the original .gdi file' >&2
	@exit 1
else
dc-disc: dc build/gdi
	$(PYTHON) tools/dc.py --disc "$$GDI"
endif

dc-check: test-port build/shckit $(SH4ZAM) $(SHINE_SRC) toolchain
	$(PYTHON) tools/gcc.py --check -j $(JOBS)
	$(PYTHON) tests/test_zam.py

PORT_SRC := $(sort $(wildcard engine/dc/*.c)) external/sh4zam/source/sw/shz_xmtrx_sw.c $(SHINE_CORE_SRC)
PORT_FLAGS := -O3 -ffast-math -ffp-contract=fast -fno-strict-aliasing -Wall -Wextra -Werror \
              -DSHZ_ATAN2F_TERMS=7 -DSHINE_SCENERY=$(SHINE_SCENERY) -Isrc -Iengine/dc -Isdk \
              -I$(SHINE)/include -isystem external/sh4zam/include -Wno-unknown-pragmas
PORT_HEADERS = $(sort $(shell find src engine/dc sdk external/sh4zam/include $(SHINE)/include -name '*.h' 2>/dev/null))
PORT_HOST := build/host$(if $(filter 0,$(SHINE_SCENERY)),/baseline)

test-port: $(PORT_HOST)/port $(PORT_HOST)/port-pal50
	$(PORT_HOST)/port
	$(PORT_HOST)/port-pal50
	$(PYTHON) tests/test_sh4zam_splash.py
$(PORT_HOST)/port-pal50: PORT_REGION = -DJGR_EU -DJGR_PAL50
$(PORT_HOST)/port $(PORT_HOST)/port-pal50: tests/port.c $(PORT_SRC) $(PORT_HEADERS) dc.mk $(SH4ZAM) $(PORT_HOST)/dc.config
	@mkdir -p $(@D)
	$(CC) -std=gnu17 -DNONMATCHING $(PORT_REGION) $(PORT_FLAGS) -idirafter sdk/include $(filter %.c,$^) -lm -o $@

export PORT_FLAGS PORT_SRC
# Record the names too, so removing a header invalidates the host binary.
$(PORT_HOST)/dc.config: FORCE
	$(call write_config,"$$SH_PREFIX" "$$PORT_FLAGS" "$$PORT_SRC" "$$CC" $(PORT_HEADERS))
