# Ultima III for the TI-99/4A - cartridge build
#
#   make            builds build/ultima38.bin  (non-inverted 378 banked cart)
#   make run        starts Classic99 with the cartridge
#   make test       builds the display/keyboard test cartridge
#   make clean; make PROF=1
#                   builds with the keyboard-poll gap profiler: in the game,
#                   '=' shows the longest stretch without a TickCount call
#                   (9901 timer counts of 21.3us) and where it began/ended,
#                   then starts a new measurement.  make clean again after.
#   make clean; make PROF=2
#                   the same without the gap profiler, whose per-poll cost
#                   distorts the per-phase frame counts
#
# Needs the tms9900 gcc toolchain (see README.md).

TOOLS   ?= $(HOME)/projects/ti99-toolchain/install
export TOOLS
CC      := $(TOOLS)/bin/tms9900-gcc
LIBGCC  := $(TOOLS)/lib/gcc/tms9900/14.2.0/libgcc.a
CLASSIC99 ?= $(HOME)/projects/classic99/build/classic99
PY      := python3

B       := build
GEN     := $(B)/gen
CFLAGS  := -O2 -fno-ivopts -fno-function-cse -std=gnu99 -fno-builtin -Wall -Wno-unused -Wno-pointer-sign \
           -Wno-char-subscripts -Wno-stringop-overflow -Wno-parentheses -Isrc -I$(GEN)
ifdef PROF
CFLAGS  += -DPROF
ifeq ($(PROF),2)
CFLAGS  += -DPROF_NOGAP
endif
endif

# resident (low RAM) C code
RES_C   := src/res.c src/sound.c
RES_ASM := src/tramp.asm src/lowlevel.asm src/dsr.asm
# banked C code
GAME_C  := $(filter-out src/game/u3new.c src/game/u3macif.c,$(wildcard src/game/*.c))
PLAT_C  := src/tigfx.c src/platform.c
BANK_C  := $(PLAT_C) $(GAME_C) $(GEN)/assets.c

all: $(B)/ultima38.bin

$(GEN)/assets.h $(GEN)/assets.c $(GEN)/databanks.bin $(GEN)/first_code_bank.txt: tools/gen_assets.py tools/gen_music.py tools/ti_image.py tools/font4x8.py
	$(PY) tools/gen_assets.py $(GEN)

$(B)/s/%.s: src/%.c src/*.h $(GEN)/assets.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -S $< -o $@

$(B)/s/game/%.s: src/game/%.c src/*.h src/game/*.h $(GEN)/assets.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -S $< -o $@

$(B)/s/assets.s: $(GEN)/assets.c $(GEN)/assets.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -S $< -o $@

$(B)/s/test/%.s: src/test/%.c src/*.h $(GEN)/assets.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -S $< -o $@

RES_S   := $(patsubst src/%.c,$(B)/s/%.s,$(RES_C))
GAME_S  := $(patsubst src/%.c,$(B)/s/%.s,$(PLAT_C) $(GAME_C)) $(B)/s/assets.s

$(B)/ultima38.bin: $(RES_S) $(GAME_S) $(RES_ASM) src/boot.asm tools/bankify.py $(GEN)/databanks.bin
	$(PY) tools/bankify.py $(B)/link $$(cat $(GEN)/first_code_bank.txt) $(GEN)/databanks.bin $@ \
	    --boot src/boot.asm --res $(RES_S) $(RES_ASM) --banked $(GAME_S) --lib $(LIBGCC)

TEST_S  := $(B)/s/test/tmain.s $(B)/s/tigfx.s $(B)/s/assets.s
$(B)/test8.bin: $(B)/s/res.s $(TEST_S) $(RES_ASM) src/boot.asm tools/bankify.py $(GEN)/databanks.bin
	$(PY) tools/bankify.py $(B)/tlink $$(cat $(GEN)/first_code_bank.txt) $(GEN)/databanks.bin $@ \
	    --boot src/boot.asm --res $(B)/s/res.s $(RES_ASM) --banked $(TEST_S) --lib $(LIBGCC)

test: $(B)/test8.bin

run: $(B)/ultima38.bin
	$(CLASSIC99) -rom $(abspath $<) &

clean:
	rm -rf $(B)

.PHONY: all run test clean
