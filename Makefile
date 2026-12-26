# FDesk - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
#
#   make            FDESK.PRG (68000) and FDESK030.PRG (68030 to 68060)
#   make test       runs test/run.py on the simulated Atari
#   make icons      draws the icons again (needs Python with Pillow)
#   make spide      spide/FDESK.PRG, for SpriNTtoMac: keyboard control and the looks of other systems
#   make clean
#
# FDesk is a SpIDE project. It is built with spcc and spasm from the spasm
# project beside this folder (SPASM to change that), so that all it needs is
# this computer's C compiler. FDESK.PRJ opens in SpIDE on the Atari too.

SPASM  ?= ../spasm
PYTHON ?= python3
BIN     = $(abspath $(SPASM))/bin
LIB     = $(abspath $(SPASM))/lib
SRC     = $(wildcard *.C *.H *.FRM *.IMG) FDESK.PRJ
STACK   = 24576
PRGS    = FDESK.PRG FDESK030.PRG
TOOLS   = $(patsubst %.C,%.TTP,$(wildcard BIN/*.C))

all: $(PRGS) $(TOOLS)

FLAGS_FDESK    =
FLAGS_FDESK030 = -m68030

%.PRG: $(SRC) $(wildcard $(LIB)/*.c $(LIB)/*.h)
	@$(MAKE) -s -C $(SPASM) tools library
	@mkdir -p build/$*
	@cp $(SRC) build/$*/
	cd build/$* && $(BIN)/spform "-L$(LIB)" FDESK.PRJ
	cd build/$* && $(BIN)/spcc $(FLAGS_$*) @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=$(STACK) -Ftos -tos-flags=7 -o $@ build/$*/BUILD.S
	@ls -l $@

$(TOOLS): BIN/%.TTP: BIN/%.C BIN/COMMON.H $(LIB)/dir.c $(LIB)/task.c
	@$(MAKE) -s -C $(SPASM) tools library
	@mkdir -p build
	$(BIN)/spcc -quiet "-L$(LIB)" -IBIN -o build/$*.S BIN/$*.C
	$(BIN)/spasm -quiet -nosym -align -Ftos -tos-flags=7 -o $@ build/$*.S
	@ls -l $@

test: all
	$(PYTHON) -W ignore test/run.py "$(abspath $(SPASM))" FDESK.PRG
	EMU_CPU=68030 $(PYTHON) -W ignore test/run.py "$(abspath $(SPASM))" FDESK030.PRG

icons:
	$(PYTHON) tools/icons.py

# for SpriNTtoMac: a 68030, everything with the keyboard, and the looks of other systems (Theme...). It has the same name as the other one
SPIDE = spide/FDESK.PRG
SPIDE_CPU = 68030
spide: $(SPIDE)
$(SPIDE): $(SRC) $(wildcard $(LIB)/*.c $(LIB)/*.h)
	@$(MAKE) -s -C $(SPASM) tools library
	@mkdir -p build/spide spide
	@cp $(SRC) build/spide/
	cd build/spide && $(BIN)/spform "-L$(LIB)" -with=hints,keyboard,themes,looks,glass FDESK.PRJ
	cd build/spide && $(BIN)/spcc -m$(SPIDE_CPU) @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=$(STACK) -Ftos -tos-flags=7 -o $@ build/spide/BUILD.S
	@ls -l $@

clean:
	rm -rf build $(PRGS) $(TOOLS)

.PHONY: all test spide icons clean
