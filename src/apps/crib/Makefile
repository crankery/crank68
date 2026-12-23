PYTHON ?= python3
VASM ?= ../../tools/bin/vasm6800_std
FLEX_IMAGE ?= ../../build/system/flex2.dsk
MKIMAGE := ../../os/flex2/tools/mkimage.py
EMU_SRC := ../../emu/src

.PHONY: all session check
all: CRIB.CMD

CRIB.CMD: build/crib.bin package.py $(MKIMAGE)
	$(PYTHON) -B package.py command $< $@

build/crib.bin: crib.s rules.inc opponent.inc screen.inc build/tables.inc
	$(VASM) -Fbin -L build/crib.lst -o $@ $<

build/tables.inc: tables.py
	mkdir -p build
	$(PYTHON) -B tables.py $@

session: build/crib-session.dsk

build/crib-session.dsk: $(FLEX_IMAGE) CRIB.CMD package.py $(MKIMAGE)
	$(PYTHON) -B package.py session $(FLEX_IMAGE) $@

check: build/crib.bin
	$(MAKE) -C ../../emu generated
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -O2 -I$(EMU_SRC) tests/crib.cpp \
	    $(EMU_SRC)/cpu/*.cpp $(EMU_SRC)/gen/*.g.cpp $(EMU_SRC)/util/*.cpp -o build/check
	build/check
