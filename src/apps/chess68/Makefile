PYTHON ?= python3
VASM ?= ../../tools/bin/vasm6800_std
FLEX_IMAGE ?= ../../build/system/flex2.dsk
MKIMAGE := ../../os/flex2/tools/mkimage.py

.PHONY: all session
all: CHESS.CMD

CHESS.CMD: build/chess.bin package.py $(MKIMAGE)
	$(PYTHON) -B package.py command $< $@

build/chess.bin: chess.s screen.inc moves.inc position.inc opponent.inc
	mkdir -p build
	$(VASM) -Fbin -L build/chess.lst -o $@ $<

session: build/chess-session.dsk

build/chess-session.dsk: $(FLEX_IMAGE) CHESS.CMD package.py $(MKIMAGE)
	$(PYTHON) -B package.py session $(FLEX_IMAGE) $@

EMU_SRC := ../../emu/src

.PHONY: check
check: build/chess.bin
	$(MAKE) -C ../../emu generated
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -O2 -I$(EMU_SRC) tests/perft.cpp \
	    $(EMU_SRC)/cpu/*.cpp $(EMU_SRC)/gen/*.g.cpp $(EMU_SRC)/util/*.cpp -o build/perft
	build/perft
