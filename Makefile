# FDesk - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
#
#   make            FDESK.PRG (68000) and FDESK030.PRG (68030 to 68060)
#   make test       runs test/run.py on the simulated Atari
#   make icons      draws the icons again (needs Python with Pillow)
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
	@test -x $(BIN)/spcc || $(MAKE) -C $(SPASM) tools library
	@mkdir -p build/$*
	@cp $(SRC) build/$*/
	cd build/$* && $(BIN)/spform "-L$(LIB)" FDESK.PRJ
	cd build/$* && $(BIN)/spcc $(FLAGS_$*) @BUILD.RSP
	$(BIN)/spasm -quiet -nosym -DSTACK=$(STACK) -Ftos -tos-flags=7 -o $@ build/$*/BUILD.S
	@ls -l $@

$(TOOLS): BIN/%.TTP: BIN/%.C BIN/COMMON.H $(LIB)/dir.c $(LIB)/task.c
	@test -x $(BIN)/spcc || $(MAKE) -C $(SPASM) tools library
	@mkdir -p build
	$(BIN)/spcc -quiet "-L$(LIB)" -IBIN -o build/$*.S BIN/$*.C
	$(BIN)/spasm -quiet -nosym -align -Ftos -tos-flags=7 -o $@ build/$*.S
	@ls -l $@

test: all
	$(PYTHON) -W ignore test/run.py "$(abspath $(SPASM))" FDESK.PRG
	EMU_CPU=68030 $(PYTHON) -W ignore test/run.py "$(abspath $(SPASM))" FDESK030.PRG

icons:
	$(PYTHON) tools/icons.py

clean:
	rm -rf build $(PRGS) $(TOOLS)

.PHONY: all test icons clean
