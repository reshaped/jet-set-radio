# The default build always checks the original and every linked section.
.DELETE_ON_ERROR:
# Multiple image goals share the object cache. Each build runs JOBS workers.
ifneq ($(word 2,$(filter all images native game complete setup setup-gdi orig/%.BIN dc dc-check dc-disc dc-files dc-images check test,$(MAKECMDGOALS))),)
.NOTPARALLEL:
endif
REGION ?= us
PAL ?= 60
export DISC REGION PAL
ifneq ($(words $(filter us eu jp,$(REGION))) $(words $(REGION)),1 1)
$(error set REGION to us, eu or jp)
endif
ifeq ($(REGION),eu)
ifneq ($(words $(filter 50 60,$(PAL))) $(words $(PAL)),1 1)
$(error set PAL to 50 or 60)
endif
endif
ifneq ($(filter clean format,$(MAKECMDGOALS)),)
ifneq ($(words $(MAKECMDGOALS)),1)
$(error run $(firstword $(filter clean format,$(MAKECMDGOALS))) by itself)
endif
endif

PYTHON ?= python3
JOBS ?= 12
SHCKIT_ROOT ?= tools/shckit
WINCC ?= $(if $(wildcard local/venv/lib/python*/site-packages/ziglang/zig),$(firstword $(wildcard local/venv/lib/python*/site-packages/ziglang/zig)) cc -target x86-windows-gnu,i686-w64-mingw32-gcc)
WINFLAGS = -O2 -std=c99
CW = build/cw/mwccwrap.exe build/cw/PluginLib3.dll
WRAP = tools/mwccwrap
HEADERS = $(WRAP)/cw_types.h $(WRAP)/host_ctx.h

.PHONY: all images native game complete test setup clean
all: game
images native game complete: build/shckit
images: $(CW)
	$(PYTHON) tools/build.py -j $(JOBS)
native: $(CW)
	$(PYTHON) tools/build.py -j $(JOBS) --native
game: $(CW)
	$(PYTHON) tools/build.py -j $(JOBS) --native $(if $(filter us,$(REGION)),--image 1ST_READ.BIN)
complete: $(CW)
	$(PYTHON) tools/build.py -j $(JOBS) --fresh --native $(if $(filter us,$(REGION)),--require-source 1ST_READ.BIN,--complete)
test:
	REGION=us $(PYTHON) -m unittest discover -s tests
setup:
	$(PYTHON) tools/disc.py "$$DISC"
build/shckit: $(SHCKIT_ROOT)/main.c $(SHCKIT_ROOT)/shckit.c $(SHCKIT_ROOT)/shckit.h Makefile build/host.config
	@mkdir -p $(@D)
	$(CC) -O2 -std=c99 $(filter %.c,$^) -o $@
build/cw/mwccwrap.exe: $(WRAP)/mwccwrap.c $(HEADERS) Makefile build/host.config
	@mkdir -p $(@D)
	$(WINCC) $(WINFLAGS) -o $@ $< -lversion
build/cw/PluginLib3.dll: $(WRAP)/pluginlib.c $(WRAP)/pluginlib3.def $(HEADERS) Makefile build/host.config
	@mkdir -p $(@D)
	$(WINCC) $(WINFLAGS) -shared -o $@ $< $(WRAP)/pluginlib3.def -DPLUGINLIB_VER=3
# Each make process writes a private file. Preserve mtimes for unchanged inputs.
define write_config
	@mkdir -p $(@D)
	@set -e; tmp=$@.$$$$; trap 'rm -f "$$tmp"' EXIT; \
	    printf '%s\n' $(1) >"$$tmp"; \
	    cmp -s "$$tmp" $@ || mv "$$tmp" $@
endef

.PHONY: FORCE
FORCE:
export WINCC WINFLAGS CC SHCKIT_ROOT
build/host.config: FORCE
	$(call write_config,"$$WINCC" "$$WINFLAGS" "$$CC" "$$SHCKIT_ROOT")
clean:
	$(PYTHON) -c 'import pathlib, shutil; p = pathlib.Path("build"); p.is_dir() and shutil.rmtree(p)'

FORMAT ?= uv run --no-project --with clang-format==22.1.8 clang-format
# Shared C fragments use .inc too. Leave the two font data tables alone.
SOURCES = find src sdk tests engine -type f \( -name '*.[ch]' -o -name '*.inc' \) \
          ! -path src/text/kanji.inc ! -path sdk/ninja/debugglyphs.inc \
          ! -path tests/kernels/sh4_fpu_approx.h

.PHONY: help lint format check
help:
	@echo 'REGION=us (default), jp or eu. For the EU port choose PAL=60 (default) or PAL=50.'
	@echo 'make setup DISC=...      extract original programs from a ZIP'
	@echo 'make setup-gdi GDI=...   extract original programs from a GDI'
	@echo 'make game / make native  rebuild retail programs and compare every byte'
	@echo 'make complete            recompile and verify every retail program'
	@echo 'make dc                  build the enhanced Dreamcast executable'
	@echo 'make dc-check            compile and link the port without a disc'
	@echo 'make dc-disc GDI=...     rebuild a separate playable disc'
	@echo 'make check               run host tests including the DC engine'
	@echo 'make lint / make format  check or apply the source style'
check: test test-port
lint:
	$(SOURCES) -exec $(FORMAT) --dry-run -Werror {} +
format:
	$(SOURCES) -exec $(FORMAT) -i {} +

include dc.mk
