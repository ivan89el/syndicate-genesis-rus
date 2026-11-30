BUILD := build

.PHONY: all rom clean toolchain

all: rom

clean:
	rm -rf $(BUILD)/rom $(BUILD)/syndicate.gen

# The ROM's code part (0x000000-0x030B13, everything below the game assets) from decompiled/, byte-identical
# to the start of the original dump: decompiled/syndicate.ld is the link order. The Sierra C 3.1 tools
# (make toolchain) run under tools/match/emu.py.
PY     := .venv/bin/python
SRC    := decompiled
RB     := $(BUILD)/rom
EMU    := $(PY) tools/match/emu.py .
LIBSRC := tools/match/toolchain/SIERRA/LIB/SRC
dos     = $(subst /,\,$(1))

OBJS    := $(addprefix $(RB)/,$(shell sed -n 's/^\t*\([A-Za-z0-9_]*\.[oO]\)(\.text)$$/\1/p' $(SRC)/syndicate.ld))
HEADERS := $(wildcard $(SRC)/*.h)

vpath %.C $(SRC)/libc $(LIBSRC)
vpath %.S $(LIBSRC)

rom: $(BUILD)/syndicate.gen

$(BUILD)/syndicate.gen: $(RB)/SYNDICATE.OUT
	size=$$(od -An -tu4 --endian=big -j64 -N4 $<); off=$$(od -An -tu4 --endian=big -j68 -N4 $<); \
	tail -c +$$((off + 1)) $< | head -c $$size > $@
	md5sum $@ | grep -q '^086e431ad5b3fb62b0dfa8ab1cd8b609 '

$(RB)/SYNDICATE.OUT: $(OBJS) $(SRC)/syndicate.ld
	$(PY) tools/match/emu.py $(RB) LINK68 -Q -m -o SYNDICATE.OUT -i '..\..\$(SRC)\syndicate.ld' > $(RB)/syndicate.map
	@! grep -A40 'Undefined Symbols' $(RB)/syndicate.map || { rm $@; exit 1; }

$(RB)/%.o: $(SRC)/%.c $(HEADERS) | $(RB)
	$(EMU) COM68 -Q -XI '$(call dos,$<)' '$(call dos,$(RB)/$*.s)'
	$(EMU) ASM68 -lAQ -o '$(call dos,$@)' '$(call dos,$(RB)/$*.s)'

$(RB)/%.o: $(SRC)/%.s $(SRC)/hw.inc $(SRC)/ram.inc $(SRC)/assets.inc | $(RB)
	$(EMU) ASM68 -Q -o '$(call dos,$@)' '$(call dos,$<)'

# Sierra C library modules as LIB/LIBC.PRO builds them, with 16-bit int; decompiled/libc has the developers' variants
$(RB)/%.O: %.C $(SRC)/libc/STDIO.H | $(RB)
	$(EMU) COM68 -Q -XI -O -Of1 '-I$(SRC)\libc' '-IC:\SIERRA\INCLUDE' '$(call dos,$<)' '$(call dos,$(RB)/$*.S)'
	$(EMU) ASM68 -lAQ -o '$(call dos,$@)' '$(call dos,$(RB)/$*.S)'

$(RB)/%.O: %.S | $(RB)
	$(EMU) ASM68 -lQ -DINT_16 -o '$(call dos,$@)' '$(call dos,$<)'

$(RB):
	mkdir -p $@

toolchain:
	tools/match/setup_toolchain.sh

# Cross-compiled Windows build of the native port: syndicate.exe and SDL3.dll.
WIN_BUILD := $(BUILD)/win
WIN_DEPS  := $(BUILD)/win-deps
SDL3_VER  := 3.4.20
SDL3_WIN  := $(WIN_DEPS)/SDL3-$(SDL3_VER)/x86_64-w64-mingw32

.PHONY: win

$(SDL3_WIN):
	mkdir -p $(WIN_DEPS)
	curl -fL https://github.com/libsdl-org/SDL/releases/download/release-$(SDL3_VER)/SDL3-devel-$(SDL3_VER)-mingw.tar.gz | tar xz -C $(WIN_DEPS)

$(WIN_BUILD)/CMakeCache.txt: | $(SDL3_WIN)
	cmake -S . -B $(WIN_BUILD) -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake \
		-DCMAKE_PREFIX_PATH=$(abspath $(SDL3_WIN))

win: | $(WIN_BUILD)/CMakeCache.txt
	cmake --build $(WIN_BUILD) -j --target syndicate
	cp $(SDL3_WIN)/bin/SDL3.dll .
